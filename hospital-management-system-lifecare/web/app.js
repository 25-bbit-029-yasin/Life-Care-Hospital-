const state = {
  stats: {},
  patients: [],
  doctors: [],
  nurses: [],
  appointments: [],
  bills: []
};

// ---------- small browser-storage helpers (private windows can block storage, so always guarded) ----------
function getStore(kind) {
  try { return window[kind]; } catch (_) { return null; }
}
function storeGet(store, key, fallback = null) {
  try {
    const v = store.getItem(key);
    return v === null ? fallback : v;
  } catch (_) { return fallback; }
}
function storeSet(store, key, value) {
  try { store.setItem(key, value); } catch (_) { /* ignore */ }
}
function storeRemove(store, key) {
  try { store.removeItem(key); } catch (_) { /* ignore */ }
}
function loadJson(store, key, fallback) {
  try { return JSON.parse(storeGet(store, key, 'null')) || fallback; } catch (_) { return fallback; }
}

// Local calendar date as YYYY-MM-DD (matches the dates the server stores)
function todayIso() {
  const d = new Date();
  const p = n => String(n).padStart(2, '0');
  return `${d.getFullYear()}-${p(d.getMonth() + 1)}-${p(d.getDate())}`;
}

// App login: the server issues this token only after the correct password (kept per browser tab)
let authToken = storeGet(getStore('sessionStorage'), 'lifecareAuthToken', '');
// Second gate (Doctors & Nurses page): token issued after the staff password
let staffToken = storeGet(getStore('sessionStorage'), 'lifecareStaffToken', '');

async function api(url, options = {}) {
  const headers = { 'Content-Type': 'application/json' };
  if (authToken) headers['X-Auth-Token'] = authToken;
  if (staffToken) headers['X-Staff-Token'] = staffToken;
  const res = await fetch(url, { ...options, headers });
  const data = await res.json().catch(() => ({}));
  if (res.status === 401 && (!url.startsWith('/api/staff/') || String(data.error || '').startsWith('Please log in'))) {
    lockApp('Session expired. Please log in again.');
    throw new Error(data.error || 'Please log in with the security password.');
  }
  if (res.status === 403) {
    lockStaff();
    throw new Error(data.error || 'Doctors & Nurses password required.');
  }
  if (!res.ok) {
    throw new Error(data.error || `Request failed (${res.status})`);
  }
  return data;
}

function showToast(msg, type = 'success') {
  const wrap = document.getElementById('toastContainer');
  const el = document.createElement('div');
  el.className = `toast ${type}`;
  el.textContent = msg;
  wrap.appendChild(el);
  setTimeout(() => el.remove(), 4000);
}

function esc(val) {
  return String(val ?? '')
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

function validatePakistanPhone(raw) {
  const cleaned = String(raw || '').replace(/[-\s]/g, '');
  if (!/^\d{11}$/.test(cleaned)) {
    throw new Error('Phone number must be exactly 11 digits (e.g. 0300-1234567).');
  }
  return cleaned;
}

function validatePakistanCnic(raw) {
  const cleaned = String(raw || '').replace(/[-\s]/g, '');
  if (!/^\d{13}$/.test(cleaned)) {
    throw new Error('CNIC must be exactly 13 digits (e.g. 35202-1234567-1).');
  }
  return cleaned;
}

function switchTab(tabId) {
  document.querySelectorAll('.nav-item').forEach(btn => {
    btn.classList.toggle('active', btn.dataset.tab === tabId);
  });
  document.querySelectorAll('.tab-panel').forEach(panel => {
    panel.classList.toggle('active', panel.id === `tab-${tabId}`);
  });
  const titles = {
    dashboard: 'Hospital Overview',
    patients: 'Patients & Electronic Medical Records',
    staff: 'Doctors & Nursing Staff',
    appointments: 'Appointments Scheduler',
    billing: 'Billing & Invoices'
  };
  document.getElementById('pageTitle').textContent = titles[tabId] || 'Life Care Hospital';
  if (tabId === 'staff') refreshStaffGate();
}

document.querySelectorAll('.nav-item').forEach(btn => {
  btn.addEventListener('click', () => switchTab(btn.dataset.tab));
});

function openModal(id) {
  populateDropdowns();
  document.getElementById(id).classList.add('open');
  if (id === 'appointmentModal') {
    resetPatientCombo();
    document.getElementById('apptEmergencyToggle').checked = false;
    toggleEmergencyFields(false);
    document.getElementById('apptDateInput').value = todayIso();
    document.getElementById('apptShiftSelect').value = 'Morning';
    document.getElementById('apptTimeInput').value = '';
    updateTimeShiftHint();
    onAppointmentPatientChange();
  }
  // Default new bills / clinical records to today so daily & monthly totals count them
  if (id === 'billModal') document.querySelector('#billForm [name="date"]').value = todayIso();
  if (id === 'recordModal') document.querySelector('#recordForm [name="date"]').value = todayIso();
}

function closeModal(id) {
  document.getElementById(id).classList.remove('open');
}

function populateDropdowns() {
  const patientOptions = state.patients
    .map(p => `<option value="${p.id}">#${p.id} — ${esc(p.name)} (${esc(p.primarySymptom)})</option>`)
    .join('');
  document.getElementById('billPatientSelect').innerHTML = patientOptions;

  const doctorOptions = state.doctors
    .map(d =>
      `<option value="${d.id}">#${d.id} — Dr. ${esc(d.name)} | ${esc(d.department)} | Room ${d.roomNumber} | ${esc(d.shift)} | PKR ${Number(d.consultationFee).toLocaleString()}${d.available ? '' : ' [Busy]'}</option>`
    )
    .join('');
  document.getElementById('apptDoctorSelect').innerHTML = doctorOptions;
}

// ---------- Searchable patient dropdown (search bar lives inside the dropdown) ----------
const combo = { activeIndex: -1, matches: [] };

function patientMatches(query) {
  const q = String(query || '').trim().toLowerCase();
  return state.patients.filter(p =>
    !q ||
    p.name.toLowerCase().includes(q) ||
    p.cnic.toLowerCase().includes(q) ||
    p.phone.toLowerCase().includes(q) ||
    p.primarySymptom.toLowerCase().includes(q) ||
    String(p.id).includes(q)
  );
}

function renderPatientCombo(query) {
  const selectedId = Number(document.getElementById('apptPatientSelect').value) || 0;
  combo.matches = patientMatches(query);
  combo.activeIndex = combo.matches.length ? 0 : -1;
  const list = document.getElementById('patientComboList');
  list.innerHTML = combo.matches.length
    ? combo.matches.map((p, i) => `
        <li role="option" class="combo-item${p.id === selectedId ? ' selected' : ''}${i === combo.activeIndex ? ' active' : ''}" data-id="${p.id}">
          <strong>#${p.id} — ${esc(p.name)}</strong>
          <span class="combo-meta">${esc(p.primarySymptom)} • CNIC ${esc(p.cnic)}</span>
        </li>`).join('')
    : '<li class="combo-empty">No matching patients found</li>';
}

function highlightComboItem(index) {
  const items = document.querySelectorAll('#patientComboList .combo-item');
  if (!items.length) return;
  combo.activeIndex = (index + items.length) % items.length;
  items.forEach((el, i) => el.classList.toggle('active', i === combo.activeIndex));
  items[combo.activeIndex].scrollIntoView({ block: 'nearest' });
}

function openPatientCombo() {
  const panel = document.getElementById('patientComboPanel');
  const search = document.getElementById('apptPatientSearch');
  panel.hidden = false;
  document.getElementById('patientComboToggle').setAttribute('aria-expanded', 'true');
  search.value = '';
  renderPatientCombo('');
  search.focus();
}

function closePatientCombo() {
  document.getElementById('patientComboPanel').hidden = true;
  document.getElementById('patientComboToggle').setAttribute('aria-expanded', 'false');
}

function selectComboPatient(id) {
  const p = state.patients.find(x => x.id === id);
  if (!p) return;
  const hidden = document.getElementById('apptPatientSelect');
  hidden.value = String(p.id);
  const label = document.getElementById('patientComboLabel');
  label.textContent = `#${p.id} — ${p.name} (${p.primarySymptom})`;
  label.classList.remove('combo-placeholder');
  closePatientCombo();
  hidden.dispatchEvent(new Event('change'));
}

function resetPatientCombo() {
  document.getElementById('apptPatientSelect').value = '';
  const label = document.getElementById('patientComboLabel');
  label.textContent = 'Select a patient...';
  label.classList.add('combo-placeholder');
  document.getElementById('apptPatientSearch').value = '';
  closePatientCombo();
}

document.getElementById('patientComboToggle').addEventListener('click', () => {
  if (document.getElementById('patientComboPanel').hidden) openPatientCombo();
  else closePatientCombo();
});
document.getElementById('apptPatientSearch').addEventListener('input', e => renderPatientCombo(e.target.value));
document.getElementById('apptPatientSearch').addEventListener('keydown', e => {
  if (e.key === 'ArrowDown') { e.preventDefault(); highlightComboItem(combo.activeIndex + 1); }
  else if (e.key === 'ArrowUp') { e.preventDefault(); highlightComboItem(combo.activeIndex - 1); }
  else if (e.key === 'Enter') {
    e.preventDefault(); // never submit the booking form from the search box
    const p = combo.matches[combo.activeIndex];
    if (p) selectComboPatient(p.id);
  } else if (e.key === 'Escape') {
    e.stopPropagation();
    closePatientCombo();
    document.getElementById('patientComboToggle').focus();
  }
});
document.getElementById('patientComboList').addEventListener('click', e => {
  const li = e.target.closest('.combo-item');
  if (li) selectComboPatient(Number(li.dataset.id));
});
document.addEventListener('click', e => {
  if (!e.target.closest('#patientCombo')) closePatientCombo();
});

// ---------- Appointment time & shift (two shifts only: Morning / Night) ----------
function shiftForTime24(hhmm) {
  const h = Number(String(hhmm || '').split(':')[0]);
  if (Number.isNaN(h)) return '';
  return h >= 8 && h < 20 ? 'Morning' : 'Night'; // Morning 08:00-19:59, Night 20:00-07:59
}

function formatTimeSlot(hhmm) {
  const [hStr, mStr] = String(hhmm || '').split(':');
  let h = Number(hStr);
  if (Number.isNaN(h) || mStr === undefined) return '';
  const suffix = h >= 12 ? 'PM' : 'AM';
  h = h % 12 === 0 ? 12 : h % 12;
  return `${String(h).padStart(2, '0')}:${mStr.slice(0, 2)} ${suffix}`;
}

function timeShiftCheck(hhmm, chosenShift) {
  const actual = shiftForTime24(hhmm);
  if (!actual) return { ok: false, msg: 'Please type the appointment time.' };
  if (actual !== chosenShift) {
    return {
      ok: false,
      msg: `${formatTimeSlot(hhmm)} falls in the ${actual} shift. Choose the ${actual} shift or change the time.`
    };
  }
  return { ok: true, msg: `${formatTimeSlot(hhmm)} is inside the ${chosenShift} shift.` };
}

function updateTimeShiftHint() {
  const hint = document.getElementById('apptTimeHint');
  const time = document.getElementById('apptTimeInput').value;
  const shift = document.getElementById('apptShiftSelect').value;
  if (!time) {
    hint.textContent = 'Type the time yourself. It must fall inside the selected shift.';
    hint.style.color = '';
    return;
  }
  const chk = timeShiftCheck(time, shift);
  hint.textContent = chk.msg;
  hint.style.color = chk.ok ? 'var(--success)' : 'var(--danger)';
}

function toggleEmergencyFields(isEmergency) {
  const wrap = document.getElementById('apptDateTimeWrap');
  const dateInput = document.getElementById('apptDateInput');
  const timeInput = document.getElementById('apptTimeInput');
  wrap.style.display = isEmergency ? 'none' : 'grid';
  dateInput.toggleAttribute('required', !isEmergency);
  timeInput.toggleAttribute('required', !isEmergency);
}

async function onAppointmentPatientChange() {
  const pid = Number(document.getElementById('apptPatientSelect').value);
  const patient = state.patients.find(p => p.id === pid);
  const box = document.getElementById('apptPatientDiseaseBox');
  const reasonInput = document.getElementById('apptReasonInput');

  if (patient) {
    box.innerHTML =
      `<strong>Patient:</strong> ${esc(patient.name)} (CNIC: ${esc(patient.cnic)} • Tel: ${esc(patient.phone)})<br/>` +
      `<strong>Registered Disease / Symptom:</strong> ${esc(patient.primarySymptom)}`;
    reasonInput.value = patient.primarySymptom;
  } else {
    box.innerHTML = 'No patient selected.';
    reasonInput.value = '';
  }
  await updateRecommendedDoctor();
}

async function updateRecommendedDoctor() {
  const pid = Number(document.getElementById('apptPatientSelect').value);
  const timeSlot = formatTimeSlot(document.getElementById('apptTimeInput').value);
  const shift = document.getElementById('apptShiftSelect').value;
  const disease = document.getElementById('apptReasonInput').value.trim();
  const emergency = document.getElementById('apptEmergencyToggle').checked;
  const banner = document.getElementById('doctorMatchBanner');

  if (!pid) {
    banner.innerHTML = '';
    return;
  }

  try {
    const rec = await api(
      `/api/appointments/recommend?patientId=${pid}&timeSlot=${encodeURIComponent(timeSlot)}&shift=${encodeURIComponent(shift)}&disease=${encodeURIComponent(disease)}&emergency=${emergency}`
    );
    if (rec.recommendedDoctorId) {
      document.getElementById('apptDoctorSelect').value = String(rec.recommendedDoctorId);
    }
    if (emergency) {
      banner.className = 'match-banner emergency';
      banner.innerHTML =
        `<strong>EMERGENCY PRIORITY (${esc(rec.inferredDepartment)}):</strong><br/>` +
        `${esc(rec.explanation)} <em>(Date &amp; time bypassed for immediate walk-in; you can still change doctor manually.)</em>`;
    } else {
      banner.className = 'match-banner';
      banner.innerHTML =
        `<strong>Smart Shift &amp; Department Match (${esc(rec.inferredShift)} Shift → ${esc(rec.inferredDepartment)}):</strong><br/>` +
        `${esc(rec.explanation)} <em>(You can manually pick another doctor above if needed.)</em>`;
    }
  } catch (err) {
    banner.className = 'match-banner manual';
    banner.textContent = err.message;
  }
}

document.getElementById('apptPatientSelect').addEventListener('change', onAppointmentPatientChange);
document.getElementById('apptShiftSelect').addEventListener('change', () => {
  updateTimeShiftHint();
  updateRecommendedDoctor();
});
document.getElementById('apptTimeInput').addEventListener('input', updateTimeShiftHint);
document.getElementById('apptTimeInput').addEventListener('change', () => {
  updateTimeShiftHint();
  updateRecommendedDoctor();
});
document.getElementById('apptReasonInput').addEventListener('change', updateRecommendedDoctor);
document.getElementById('apptEmergencyToggle').addEventListener('change', e => {
  toggleEmergencyFields(e.target.checked);
  updateRecommendedDoctor();
});

document.getElementById('apptDoctorSelect').addEventListener('change', () => {
  const did = Number(document.getElementById('apptDoctorSelect').value);
  const doc = state.doctors.find(d => d.id === did);
  const banner = document.getElementById('doctorMatchBanner');
  if (doc) {
    banner.className = 'match-banner manual';
    banner.innerHTML =
      `<strong>Manual Selection:</strong> Dr. ${esc(doc.name)} (${esc(doc.department)} • Room ${doc.roomNumber} • ${esc(doc.shift)} Shift • Fee PKR ${Number(doc.consultationFee).toLocaleString()})`;
  }
});

async function loadAllData() {
  try {
    const query = document.getElementById('patientSearch').value.trim();
    const [stats, patients, doctors, nurses, appointments, bills] = await Promise.all([
      api('/api/stats'),
      api('/api/patients' + (query ? `?q=${encodeURIComponent(query)}` : '')),
      api('/api/doctors'),
      api('/api/nurses'),
      api('/api/appointments'),
      api('/api/bills')
    ]);
    state.stats = stats;
    state.patients = patients;
    state.doctors = doctors;
    state.nurses = nurses;
    state.appointments = appointments;
    state.bills = bills;
    renderAll();
  } catch (err) {
    if (!document.body.classList.contains('locked')) showToast(err.message, 'error');
  }
}

function renderAll() {
  renderDashboard();
  renderPatients();
  renderStaff();
  renderAppointments();
  renderBills();
}

// ---------- Dashboard KPI cards: Daily / Monthly / Yearly view + Reset ----------
const KPI_CARDS = [
  { id: 'patients', label: 'Registered Patients', cls: '' },
  { id: 'staff', label: 'Medical Staff', cls: 'teal' },
  { id: 'appointments', label: 'Appointments', cls: 'amber' },
  { id: 'revenue', label: 'Collected Revenue', cls: 'green' }
];
const KPI_PERIODS = [['daily', 'Daily'], ['monthly', 'Monthly'], ['yearly', 'Yearly']];
const PERIOD_WORD = { daily: 'today', monthly: 'this month', yearly: 'this year' };

// Chosen period per card, and "reset" baselines per card+period. Kept in this browser only.
const kpiPeriods = loadJson(getStore('localStorage'), 'ptutKpiPeriods', {});
const kpiBase = loadJson(getStore('localStorage'), 'ptutKpiBase', {});
function saveKpiPrefs() {
  const ls = getStore('localStorage');
  if (!ls) return;
  storeSet(ls, 'ptutKpiPeriods', JSON.stringify(kpiPeriods));
  storeSet(ls, 'ptutKpiBase', JSON.stringify(kpiBase));
}

function periodKey(period, iso) {
  if (period === 'monthly') return iso.slice(0, 7);
  if (period === 'yearly') return iso.slice(0, 4);
  return iso.slice(0, 10);
}
function inPeriod(dateStr, period) {
  const d = String(dateStr || '').slice(0, 10);
  return d.length === 10 && periodKey(period, d) === periodKey(period, todayIso());
}
const money = n => `PKR ${Number(n || 0).toLocaleString()}`;

// Raw (un-reset) figure for the chosen period plus the text lines shown under it
function computeKpi(id, period) {
  const word = PERIOD_WORD[period];
  if (id === 'patients') {
    const list = state.patients.filter(p => inPeriod(p.registeredDate, period));
    return {
      raw: list.length,
      sub: `${list.filter(p => p.admitted).length} admitted ${word}`,
      total: `All time: ${state.patients.length} patients • ${state.stats.admittedPatients ?? 0} admitted now`
    };
  }
  if (id === 'staff') {
    const d = state.doctors.filter(x => inPeriod(x.registeredDate, period)).length;
    const n = state.nurses.filter(x => inPeriod(x.registeredDate, period)).length;
    const s = state.stats;
    return {
      raw: d + n,
      sub: `${d} doctors • ${n} nurses joined ${word}`,
      total: `All time: ${(s.totalDoctors ?? 0) + (s.totalNurses ?? 0)} staff • ${s.availableDoctors ?? 0}/${s.totalDoctors ?? 0} doctors available`
    };
  }
  if (id === 'appointments') {
    const list = state.appointments.filter(a => inPeriod(a.date, period));
    const c = st => list.filter(a => a.status === st).length;
    return {
      raw: list.length,
      sub: `${c('Scheduled')} scheduled • ${c('Completed')} completed • ${c('Cancelled')} cancelled`,
      total: `All time: ${state.appointments.length} appointments`
    };
  }
  const inP = state.bills.filter(b => inPeriod(b.date, period));
  const paid = inP.filter(b => b.paid).reduce((sum, b) => sum + Number(b.total || 0), 0);
  const pending = inP.filter(b => !b.paid).reduce((sum, b) => sum + Number(b.total || 0), 0);
  return {
    raw: paid,
    sub: `${money(pending)} pending ${word}`,
    total: `All time: ${money(state.stats.collectedRevenue)} collected`,
    isMoney: true
  };
}

function renderKpis() {
  document.getElementById('kpiGrid').innerHTML = KPI_CARDS.map(card => {
    const period = kpiPeriods[card.id] || 'daily';
    const k = computeKpi(card.id, period);
    const base = kpiBase[`${card.id}:${period}`];
    const baseActive = !!base && base.key === periodKey(period, todayIso());
    const shown = baseActive ? Math.max(0, k.raw - base.value) : k.raw;
    const tabs = KPI_PERIODS.map(([p, name]) =>
      `<button type="button" class="period-tab${p === period ? ' active' : ''}" data-kpi="${card.id}" data-period="${p}">${name}</button>`
    ).join('');
    return `
      <div class="kpi-card ${card.cls}">
        <div class="kpi-label">${card.label}</div>
        <div class="period-tabs" role="group" aria-label="${card.label} period">${tabs}</div>
        <div class="kpi-val">${k.isMoney ? money(shown) : shown}</div>
        <div class="kpi-sub">${k.sub}</div>
        <div class="kpi-sub kpi-total">${k.total}</div>
        <div class="kpi-actions">
          <button type="button" class="kpi-reset" data-kpi-reset="${card.id}" title="Restart this counter from zero">&#8634; Reset</button>
          ${baseActive ? `<button type="button" class="kpi-undo" data-kpi-undo="${card.id}">Undo reset</button>` : ''}
        </div>
      </div>`;
  }).join('');
}

document.getElementById('kpiGrid').addEventListener('click', e => {
  const tab = e.target.closest('[data-period]');
  const reset = e.target.closest('[data-kpi-reset]');
  const undo = e.target.closest('[data-kpi-undo]');
  if (tab) {
    kpiPeriods[tab.dataset.kpi] = tab.dataset.period;
    saveKpiPrefs();
    renderKpis();
  } else if (reset) {
    const id = reset.dataset.kpiReset;
    const card = KPI_CARDS.find(c => c.id === id);
    const period = kpiPeriods[id] || 'daily';
    if (!confirm(`Reset "${card.label}" (${KPI_PERIODS.find(p => p[0] === period)[1]}) to zero?\n\nYour records are NOT deleted — only this dashboard counter restarts from now.`)) return;
    kpiBase[`${id}:${period}`] = { key: periodKey(period, todayIso()), value: computeKpi(id, period).raw };
    saveKpiPrefs();
    renderKpis();
    showToast(`${card.label} counter reset.`);
  } else if (undo) {
    delete kpiBase[`${undo.dataset.kpiUndo}:${kpiPeriods[undo.dataset.kpiUndo] || 'daily'}`];
    saveKpiPrefs();
    renderKpis();
  }
});

function renderDashboard() {
  renderKpis();

  document.getElementById('dashAppointments').innerHTML = state.appointments.length
    ? state.appointments.slice(0, 5).map(a => `
        <div class="invoice-row">
          <div>
            <strong>${esc(a.patientName)}</strong> → ${esc(a.doctorName)} (Room ${a.doctorRoom || '-'})
            <div class="muted">${esc(a.date)} • ${esc(a.timeSlot)} — ${esc(a.reason)}</div>
          </div>
          <span class="badge ${a.timeSlot && a.timeSlot.includes('EMERGENCY') ? 'badge-danger' : a.status === 'Completed' ? 'badge-success' : a.status === 'Cancelled' ? 'badge-danger' : 'badge-info'}">${esc(a.timeSlot && a.timeSlot.includes('EMERGENCY') ? 'EMERGENCY' : a.status)}</span>
        </div>
      `).join('')
    : '<p class="muted">No appointments booked yet.</p>';

  const admitted = state.patients.filter(p => p.admitted);
  document.getElementById('dashWards').innerHTML = admitted.length
    ? admitted.map(p => `
        <div class="invoice-row">
          <div>
            <strong>Room ${p.assignedRoom}</strong> — ${esc(p.name)}
            <div class="muted">${esc(p.primarySymptom)} • CNIC ${esc(p.cnic)}</div>
          </div>
          <button class="btn btn-outline btn-sm" onclick="dischargePatient(${p.id})">Discharge</button>
        </div>
      `).join('')
    : '<p class="muted">No patients currently admitted to wards.</p>';
}

function renderPatients() {
  const tbody = document.getElementById('patientsTable');
  tbody.innerHTML = state.patients.map(p => `
    <tr>
      <td><strong>#${p.id}</strong></td>
      <td>
        <strong>${esc(p.name)}</strong>
        <div class="muted">${p.age}y • ${esc(p.gender)} • Tel: ${esc(p.phone)}</div>
        <div class="muted">CNIC: ${esc(p.cnic)}</div>
      </td>
      <td><span class="badge ${p.bloodGroup === 'Not Specified' ? 'badge-muted' : 'badge-danger'}">${esc(p.bloodGroup)}</span></td>
      <td>${esc(p.primarySymptom)}</td>
      <td>
        ${p.admitted
          ? `<span class="badge badge-warning">Room ${p.assignedRoom}</span>`
          : `<span class="badge badge-muted">Outpatient</span>`}
      </td>
      <td>
        <button class="btn btn-outline btn-sm" onclick="openEmrModal(${p.id})">
          Records (${p.medicalHistory.length})
        </button>
      </td>
      <td>
        <div class="actions-row">
          ${p.admitted
            ? `<button class="btn btn-success btn-sm" onclick="dischargePatient(${p.id})">Discharge</button>`
            : `<button class="btn btn-outline btn-sm" onclick="admitPatientPrompt(${p.id})">Admit</button>`}
          <button class="btn btn-danger btn-sm" onclick="deletePatient(${p.id})">Delete</button>
        </div>
      </td>
    </tr>
  `).join('') || '<tr><td colspan="7" class="muted">No matching patients found.</td></tr>';
}

function renderStaff() {
  document.getElementById('doctorsGrid').innerHTML = state.doctors.map(d => `
    <div class="staff-card">
      <div class="staff-top">
        <div>
          <div class="staff-name">Dr. ${esc(d.name)}</div>
          <div class="staff-meta">#${d.id} • ${esc(d.specialization)}</div>
        </div>
        <span class="badge ${d.available ? 'badge-success' : 'badge-warning'}">
          ${d.available ? 'Available' : 'Busy'}
        </span>
      </div>
      <div class="staff-meta">Department: <strong>${esc(d.department)}</strong> • <strong>Room ${d.roomNumber}</strong></div>
      <div class="staff-meta">Shift: <span class="badge badge-info">${esc(d.shift)}</span> • Fee: <strong>PKR ${Number(d.consultationFee).toLocaleString()}</strong></div>
      <div class="staff-meta">CNIC: ${esc(d.cnic)} • Tel: ${esc(d.phone)}</div>
      <div class="actions-row" style="margin-top:6px;">
        <button class="btn btn-outline btn-sm" onclick="toggleDoctor(${d.id}, ${!d.available})">
          Mark ${d.available ? 'Busy' : 'Available'}
        </button>
        <button class="btn btn-primary btn-sm" onclick="openDoctorModal(${d.id})">Edit</button>
        <button class="btn btn-danger btn-sm" onclick="deleteDoctor(${d.id})">Remove</button>
      </div>
    </div>
  `).join('');

  document.getElementById('nursesGrid').innerHTML = state.nurses.map(n => `
    <div class="staff-card" style="border-top-color: var(--accent);">
      <div class="staff-top">
        <div>
          <div class="staff-name">${esc(n.name)}</div>
          <div class="staff-meta">#${n.id} • ${esc(n.department)}</div>
        </div>
        <span class="badge badge-info">${esc(n.shift)} Shift</span>
      </div>
      <div class="staff-meta">Ward: <strong>${esc(n.assignedWard)}</strong></div>
      <div class="staff-meta">CNIC: ${esc(n.cnic)} • Tel: ${esc(n.phone)}</div>
      <div class="actions-row" style="margin-top:6px;">
        <button class="btn btn-primary btn-sm" onclick="openNurseModal(${n.id})">Edit</button>
        <button class="btn btn-danger btn-sm" onclick="deleteNurse(${n.id})">Remove</button>
      </div>
    </div>
  `).join('');
}

function renderAppointments() {
  document.getElementById('appointmentsTable').innerHTML = state.appointments.map(a => {
    const isEmergency = a.timeSlot && a.timeSlot.includes('EMERGENCY');
    return `
      <tr>
        <td><strong>#${a.id}</strong></td>
        <td>
          <strong>${esc(a.patientName)}</strong>
          <div class="muted">${esc(a.patientPhone || '')}</div>
        </td>
        <td>
          <strong>${esc(a.doctorName)}</strong>
          <div class="muted">${esc(a.doctorDepartment)} • Room ${a.doctorRoom || '-'} • ${esc(a.doctorShift)}</div>
        </td>
        <td>
          ${isEmergency
            ? `<span class="badge badge-danger">EMERGENCY</span><div class="muted">${esc(a.date)}</div>`
            : `${esc(a.date)}<div class="muted">${esc(a.timeSlot)}</div>`}
        </td>
        <td>${esc(a.reason)}</td>
        <td>
          <span class="badge ${a.status === 'Completed' ? 'badge-success' : a.status === 'Cancelled' ? 'badge-danger' : 'badge-info'}">
            ${esc(a.status)}
          </span>
        </td>
        <td>
          <div class="actions-row">
            <button class="btn btn-outline btn-sm" onclick="viewAppointmentSlip(${a.id})">Slip / Invoice</button>
            ${a.status === 'Scheduled' ? `
              <button class="btn btn-success btn-sm" onclick="updateApptStatus(${a.id}, 'Completed')">Complete</button>
              <button class="btn btn-danger btn-sm" onclick="updateApptStatus(${a.id}, 'Cancelled')">Cancel</button>
            ` : ''}
          </div>
        </td>
      </tr>
    `;
  }).join('');
}

function renderBills() {
  document.getElementById('billsTable').innerHTML = state.bills.map(b => `
    <tr>
      <td><strong>#${b.billId}</strong></td>
      <td><span class="badge ${b.billType === 'Inpatient' ? 'badge-warning' : 'badge-info'}">${esc(b.billType)}Bill</span></td>
      <td>${esc(b.patientName)} (#${b.patientId})</td>
      <td>${esc(b.date)}</td>
      <td>PKR ${Number(b.subtotal).toLocaleString()}</td>
      <td>PKR ${Number(b.tax).toLocaleString()}</td>
      <td><strong>PKR ${Number(b.total).toLocaleString()}</strong></td>
      <td><span class="badge ${b.paid ? 'badge-success' : 'badge-danger'}">${b.paid ? 'PAID' : 'UNPAID'}</span></td>
      <td>
        <div class="actions-row">
          <button class="btn btn-outline btn-sm" onclick="viewInvoice(${b.billId})">Invoice</button>
          ${!b.paid ? `<button class="btn btn-success btn-sm" onclick="payBill(${b.billId})">Mark Paid</button>` : ''}
        </div>
      </td>
    </tr>
  `).join('');
}

// Prints only the slip/invoice, from a hidden frame, so it never depends on the page behind it
function printInvoice() {
  const body = document.getElementById('invoiceBody');
  if (!body || !body.innerHTML.trim()) return;
  const old = document.getElementById('printFrame');
  if (old) old.remove();
  const frame = document.createElement('iframe');
  frame.id = 'printFrame';
  frame.setAttribute('aria-hidden', 'true');
  frame.style.cssText = 'position:fixed;right:0;bottom:0;width:0;height:0;border:0;visibility:hidden;';
  document.body.appendChild(frame);
  const title = document.getElementById('invoiceModalTitle').textContent;
  const doc = frame.contentWindow.document;
  doc.open();
  doc.write(`<!doctype html><html><head><meta charset="utf-8"><title>${esc(title)}</title>
    <link rel="stylesheet" href="/styles.css"><style>body{background:#fff;padding:18px;}</style></head>
    <body>${body.innerHTML}</body></html>`);
  doc.close();
  const waits = [...doc.querySelectorAll('link[rel="stylesheet"]')].map(l =>
    new Promise(r => { if (l.sheet) r(); else { l.onload = r; l.onerror = r; } })
  ).concat([...doc.images].map(i =>
    i.complete ? Promise.resolve() : new Promise(r => { i.onload = r; i.onerror = r; })
  ));
  Promise.race([Promise.all(waits), new Promise(r => setTimeout(r, 2500))]).then(() => {
    frame.contentWindow.focus();
    frame.contentWindow.print();
  });
}

function openAppointmentSlipModal(appt, bill) {
  document.getElementById('invoiceModalTitle').textContent =
    `Life Care Hospital — Patient Slip & Invoice (#${appt.id})`;

  const payButton = bill && !bill.paid
    ? `<button class="btn btn-success" onclick="payBillFromSlip(${bill.billId}, ${appt.id})">Mark Paid</button>`
    : '';

  const fee = bill ? bill.consultationFee : appt.doctorFee;
  const tax = bill ? bill.tax : (fee * 0.05);
  const total = bill ? bill.total : (fee + tax);
  const paidFlag = bill ? bill.paid : false;
  const isEmergency = appt.timeSlot && appt.timeSlot.includes('EMERGENCY');

  document.getElementById('invoiceBody').innerHTML = `
    <div class="invoice-box">
      <div class="invoice-brand-head">
        <div class="invoice-brand-left">
          <img src="/lifecare-logo.svg" alt="Life Care Hospital" class="invoice-logo" />
          <div>
            <strong>Life Care Hospital</strong>
            <div class="muted">Token #${appt.id}${bill ? ` • Invoice #${bill.billId}` : ''}</div>
          </div>
        </div>
        <div>
          ${isEmergency ? '<span class="badge badge-danger" style="margin-right:6px;">EMERGENCY</span>' : ''}
          <span class="badge ${paidFlag ? 'badge-success' : 'badge-danger'}">${paidFlag ? 'PAID' : 'UNPAID'}</span>
        </div>
      </div>

      <div class="slip-room-highlight">
        <div>
          <div class="muted">Proceed To Consultation Room</div>
          <strong style="font-size:1.15rem;color:#0369a1;">Room #${appt.doctorRoom || '-'} — ${esc(appt.doctorName)}</strong>
          <div class="muted">${esc(appt.doctorDepartment)} • ${esc(appt.doctorShift)} Shift</div>
        </div>
        <div style="text-align:right;">
          <div class="muted">${esc(appt.date)}</div>
          <strong>${esc(appt.timeSlot)}</strong>
        </div>
      </div>

      <div class="invoice-row"><span>Patient Name</span><strong>${esc(appt.patientName)} (#${appt.patientId})</strong></div>
      <div class="invoice-row"><span>CNIC / Phone</span><span>${esc(appt.patientCnic || '-')} • ${esc(appt.patientPhone || '-')}</span></div>
      <div class="invoice-row"><span>Disease / Reason for Visit</span><strong>${esc(appt.reason)}</strong></div>
      <div class="invoice-row"><span>Doctor Consultation Fee</span><span>PKR ${Number(fee).toLocaleString()}</span></div>
      <div class="invoice-row"><span>Healthcare Tax (5%)</span><span>PKR ${Number(tax).toLocaleString()}</span></div>
      <div class="invoice-total"><span>Total Payable</span><span>PKR ${Number(total).toLocaleString()}</span></div>
    </div>
  `;

  document.getElementById('invoiceFooter').innerHTML = `
    <button class="btn btn-outline" onclick="closeModal('invoiceModal')">Close</button>
    ${payButton}
    <button class="btn btn-primary" onclick="printInvoice()">Print Patient Invoice</button>
  `;
  openModal('invoiceModal');
}

function viewAppointmentSlip(appointmentId) {
  const appt = state.appointments.find(a => a.id === appointmentId);
  if (!appt) return;
  const bill = state.bills.find(b => b.billId === appt.billId);
  openAppointmentSlipModal(appt, bill);
}

async function payBillFromSlip(billId, appointmentId) {
  try {
    await api('/api/bills/pay', {
      method: 'PUT',
      body: JSON.stringify({ billId })
    });
    showToast(`Invoice #${billId} marked PAID.`);
    await loadAllData();
    viewAppointmentSlip(appointmentId);
  } catch (err) {
    showToast(err.message, 'error');
  }
}

async function admitPatientPrompt(patientId) {
  const room = prompt('Enter room number to admit patient (e.g. 210):');
  if (!room) return;
  try {
    await api('/api/patients/admit', {
      method: 'PUT',
      body: JSON.stringify({ patientId, roomNumber: Number(room) })
    });
    showToast(`Patient #${patientId} admitted to Room ${room}.`);
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

async function dischargePatient(patientId) {
  try {
    await api('/api/patients/discharge', {
      method: 'PUT',
      body: JSON.stringify({ patientId })
    });
    showToast(`Patient #${patientId} discharged.`);
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

async function deletePatient(id) {
  if (!confirm(`Delete Patient #${id}?`)) return;
  try {
    await api(`/api/patients?id=${id}`, { method: 'DELETE' });
    showToast(`Patient #${id} deleted.`);
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

async function toggleDoctor(doctorId, available) {
  try {
    await api('/api/doctors/availability', {
      method: 'PUT',
      body: JSON.stringify({ doctorId, available })
    });
    showToast('Doctor availability updated.');
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

async function deleteDoctor(id) {
  if (!confirm(`Remove Doctor #${id}?`)) return;
  try {
    await api(`/api/doctors?id=${id}`, { method: 'DELETE' });
    showToast(`Doctor #${id} removed.`);
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

async function deleteNurse(id) {
  if (!confirm(`Remove Nurse #${id}?`)) return;
  try {
    await api(`/api/nurses?id=${id}`, { method: 'DELETE' });
    showToast(`Nurse #${id} removed.`);
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

// ---------- App login / lock ----------
// ---------- Doctors & Nurses password gate ----------
function refreshStaffGate() {
  const open = !!staffToken;
  document.getElementById('staffGate').style.display = open ? 'none' : '';
  document.getElementById('staffContent').style.display = open ? '' : 'none';
  if (!open) {
    document.getElementById('staffGateError').textContent = '';
    setTimeout(() => { const i = document.getElementById('staffGateInput'); if (i) i.focus(); }, 50);
  }
}

function lockStaff(silent) {
  staffToken = '';
  storeRemove(getStore('sessionStorage'), 'lifecareStaffToken');
  ['doctorModal', 'nurseModal', 'staffPasswordModal'].forEach(id => { const el = document.getElementById(id); if (el) el.classList.remove('open'); });
  refreshStaffGate();
}

document.getElementById('staffGateForm').addEventListener('submit', async e => {
  e.preventDefault();
  const input = document.getElementById('staffGateInput');
  const err = document.getElementById('staffGateError');
  err.textContent = '';
  try {
    const data = await api('/api/staff/unlock', { method: 'POST', body: JSON.stringify({ password: input.value }) });
    staffToken = data.staffToken;
    storeSet(getStore('sessionStorage'), 'lifecareStaffToken', staffToken);
    input.value = '';
    refreshStaffGate();
  } catch (ex) {
    err.textContent = ex.message;
    input.select();
  }
});

function openStaffPasswordModal() {
  document.getElementById('staffPasswordForm').reset();
  openModal('staffPasswordModal');
}

document.getElementById('staffPasswordForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  if (f.newPassword !== f.confirmPassword) {
    showToast('New password and confirmation do not match.', 'error');
    return;
  }
  try {
    const data = await api('/api/staff/password', { method: 'POST', body: JSON.stringify({ currentPassword: f.currentPassword, newPassword: f.newPassword }) });
    staffToken = data.staffToken;
    storeSet(getStore('sessionStorage'), 'lifecareStaffToken', staffToken);
    e.target.reset();
    closeModal('staffPasswordModal');
    showToast('Doctors & Nurses password changed.');
  } catch (err) {
    showToast(err.message, 'error');
  }
});

function showLogin(message) {
  document.body.classList.add('locked');
  document.getElementById('loginError').textContent = message || '';
  setTimeout(() => document.getElementById('loginPasswordInput').focus(), 50);
}

function lockApp(message) {
  authToken = '';
  storeRemove(getStore('sessionStorage'), 'lifecareAuthToken');
  lockStaff(true);
  ['doctorModal', 'nurseModal', 'passwordModal', 'staffPasswordModal', 'appointmentModal', 'patientModal', 'invoiceModal']
    .forEach(id => { const el = document.getElementById(id); if (el) el.classList.remove('open'); });
  showLogin(message || '');
}

document.getElementById('loginForm').addEventListener('submit', async e => {
  e.preventDefault();
  const input = document.getElementById('loginPasswordInput');
  const err = document.getElementById('loginError');
  const btn = document.getElementById('loginBtn');
  btn.disabled = true;
  err.textContent = '';
  try {
    const res = await fetch('/api/auth/login', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ password: input.value })
    });
    const data = await res.json().catch(() => ({}));
    if (!res.ok || !data.token) {
      err.textContent = data.error || 'Incorrect password.';
      input.select();
      return;
    }
    authToken = data.token;
    storeSet(getStore('sessionStorage'), 'lifecareAuthToken', authToken);
    input.value = '';
    document.body.classList.remove('locked');
    switchTab('dashboard');
    loadAllData();
  } catch (_) {
    err.textContent = 'Could not reach the server.';
  } finally {
    btn.disabled = false;
  }
});

function openPasswordModal() {
  document.getElementById('passwordForm').reset();
  openModal('passwordModal');
}

document.getElementById('passwordForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  if (f.newPassword !== f.confirmPassword) {
    showToast('New password and confirmation do not match.', 'error');
    return;
  }
  try {
    const res = await fetch('/api/auth/password', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json', 'X-Auth-Token': authToken },
      body: JSON.stringify({ currentPassword: f.currentPassword, newPassword: f.newPassword })
    });
    const data = await res.json().catch(() => ({}));
    if (res.status === 401 && data.error && data.error.startsWith('Please log in')) { lockApp('Session expired. Please log in again.'); return; }
    if (!res.ok) throw new Error(data.error || 'Could not change password.');
    authToken = data.token; // the server logs out older sessions, so keep the new token
    storeSet(getStore('sessionStorage'), 'lifecareAuthToken', authToken);
    e.target.reset();
    closeModal('passwordModal');
    showToast('Password changed. Use the new password next time.');
  } catch (err) {
    showToast(err.message, 'error');
  }
});

// ---------- Add / Edit doctor & nurse (same form, edit mode when an id is passed) ----------
function fillForm(form, values) {
  Object.entries(values).forEach(([name, val]) => {
    if (form.elements[name]) form.elements[name].value = val ?? '';
  });
}

function openDoctorModal(id) {
  const form = document.getElementById('doctorForm');
  form.reset();
  const d = id ? state.doctors.find(x => x.id === id) : null;
  document.getElementById('doctorIdInput').value = d ? d.id : '';
  document.getElementById('doctorModalTitle').textContent = d ? `Edit Doctor #${d.id}` : 'Add Doctor';
  document.getElementById('doctorSubmitBtn').textContent = d ? 'Save Changes' : 'Register Doctor';
  if (d) {
    fillForm(form, {
      name: d.name, age: d.age, gender: d.gender, phone: d.phone, cnic: d.cnic,
      department: d.department, specialization: d.specialization, shift: d.shift,
      roomNumber: d.roomNumber, consultationFee: d.consultationFee, baseSalary: d.baseSalary
    });
  }
  openModal('doctorModal');
}

function openNurseModal(id) {
  const form = document.getElementById('nurseForm');
  form.reset();
  const n = id ? state.nurses.find(x => x.id === id) : null;
  document.getElementById('nurseIdInput').value = n ? n.id : '';
  document.getElementById('nurseModalTitle').textContent = n ? `Edit Nurse #${n.id}` : 'Add Nurse';
  document.getElementById('nurseSubmitBtn').textContent = n ? 'Save Changes' : 'Register Nurse';
  if (n) {
    fillForm(form, {
      name: n.name, age: n.age, gender: n.gender, phone: n.phone, cnic: n.cnic,
      department: n.department, assignedWard: n.assignedWard, shift: n.shift, baseSalary: n.baseSalary
    });
  }
  openModal('nurseModal');
}

async function updateApptStatus(appointmentId, status) {
  try {
    await api('/api/appointments/status', {
      method: 'PUT',
      body: JSON.stringify({ appointmentId, status })
    });
    showToast(`Appointment #${appointmentId} marked ${status}.`);
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

async function payBill(billId) {
  try {
    await api('/api/bills/pay', {
      method: 'PUT',
      body: JSON.stringify({ billId })
    });
    showToast(`Invoice #${billId} marked PAID.`);
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
}

function openEmrModal(patientId) {
  const p = state.patients.find(x => x.id === patientId);
  if (!p) return;
  document.getElementById('recordPatientId').value = p.id;
  document.getElementById('emrPatientHeader').innerHTML =
    `<strong>#${p.id} ${esc(p.name)}</strong> (${p.age}y, ${esc(p.gender)}) • CNIC: ${esc(p.cnic)} • Blood: <strong>${esc(p.bloodGroup)}</strong>`;
  document.getElementById('emrList').innerHTML = p.medicalHistory.length
    ? p.medicalHistory.map(r => `
        <div class="emr-item">
          <div><strong>${esc(r.date)}</strong> — ${esc(r.diagnosis)}</div>
          <div>Rx: ${esc(r.prescription)}</div>
          <div class="muted">Doctor: ${esc(r.doctorName)}</div>
        </div>
      `).join('')
    : '<p class="muted">No medical records yet.</p>';
  openModal('recordModal');
}

function viewInvoice(billId) {
  const b = state.bills.find(x => x.billId === billId);
  if (!b) return;
  document.getElementById('invoiceModalTitle').textContent = `Life Care Hospital — Patient Invoice (#${b.billId})`;
  const extraRows = b.billType === 'Inpatient'
    ? `<div class="invoice-row"><span>Room Stay (${b.daysAdmitted}d × PKR ${b.dailyRoomRate})</span><span>PKR ${(b.daysAdmitted * b.dailyRoomRate).toLocaleString()}</span></div>
       <div class="invoice-row"><span>Procedure Fee</span><span>PKR ${Number(b.procedureFee).toLocaleString()}</span></div>`
    : `<div class="invoice-row"><span>Lab / Diagnostics Fee</span><span>PKR ${Number(b.labFee).toLocaleString()}</span></div>`;

  document.getElementById('invoiceBody').innerHTML = `
    <div class="invoice-box">
      <div class="invoice-brand-head">
        <div class="invoice-brand-left">
          <img src="/lifecare-logo.svg" alt="Life Care Hospital" class="invoice-logo" />
          <div>
            <strong>Life Care Hospital</strong>
            <div class="muted">${esc(b.billType)} Invoice #${b.billId}</div>
          </div>
        </div>
        <span class="badge ${b.paid ? 'badge-success' : 'badge-danger'}">${b.paid ? 'PAID' : 'UNPAID'}</span>
      </div>
      <div class="muted" style="margin-bottom:12px;">Patient: <strong>${esc(b.patientName)} (#${b.patientId})</strong> • Date: ${esc(b.date)}</div>
      <div class="invoice-row"><span>Consultation Fee</span><span>PKR ${Number(b.consultationFee).toLocaleString()}</span></div>
      <div class="invoice-row"><span>Medicine Fee</span><span>PKR ${Number(b.medicineFee).toLocaleString()}</span></div>
      ${extraRows}
      <div class="invoice-row"><span>Subtotal</span><span>PKR ${Number(b.subtotal).toLocaleString()}</span></div>
      <div class="invoice-row"><span>Service Tax (5%)</span><span>PKR ${Number(b.tax).toLocaleString()}</span></div>
      <div class="invoice-total"><span>Total Payable</span><span>PKR ${Number(b.total).toLocaleString()}</span></div>
    </div>
  `;
  document.getElementById('invoiceFooter').innerHTML = `
    <button class="btn btn-outline" onclick="closeModal('invoiceModal')">Close</button>
    <button class="btn btn-primary" onclick="printInvoice()">Print Patient Invoice</button>
  `;
  openModal('invoiceModal');
}

// Form Listeners
document.getElementById('patientAdmitSelect').addEventListener('change', e => {
  document.getElementById('patientRoomWrap').style.display = e.target.value === 'true' ? 'flex' : 'none';
});

document.getElementById('billTypeSelect').addEventListener('change', e => {
  const isIn = e.target.value === 'Inpatient';
  document.getElementById('labFeeWrap').style.display = isIn ? 'none' : 'flex';
  document.querySelectorAll('.inpatient-field').forEach(el => {
    el.style.display = isIn ? 'flex' : 'none';
  });
});

document.getElementById('patientSearch').addEventListener('input', () => {
  loadAllData();
});

document.getElementById('patientForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  try {
    validatePakistanPhone(f.phone);
    validatePakistanCnic(f.cnic);
    await api('/api/patients', {
      method: 'POST',
      body: JSON.stringify({
        ...f,
        age: Number(f.age),
        admitted: f.admitted === 'true',
        assignedRoom: Number(f.assignedRoom || 0)
      })
    });
    e.target.reset();
    document.getElementById('patientRoomWrap').style.display = 'none';
    closeModal('patientModal');
    showToast('Patient registered with validated CNIC & Phone.');
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
});

document.getElementById('doctorForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  try {
    validatePakistanPhone(f.phone);
    validatePakistanCnic(f.cnic);
    const isEdit = !!f.id;
    await api('/api/doctors', {
      method: isEdit ? 'PUT' : 'POST',
      body: JSON.stringify({
        ...f,
        id: Number(f.id) || 0,
        age: Number(f.age),
        baseSalary: Number(f.baseSalary),
        consultationFee: Number(f.consultationFee),
        roomNumber: Number(f.roomNumber),
        available: true
      })
    });
    e.target.reset();
    closeModal('doctorModal');
    showToast(isEdit ? 'Doctor details updated.' : 'Doctor registered.');
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
});

document.getElementById('nurseForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  try {
    validatePakistanPhone(f.phone);
    validatePakistanCnic(f.cnic);
    const isEdit = !!f.id;
    await api('/api/nurses', {
      method: isEdit ? 'PUT' : 'POST',
      body: JSON.stringify({
        ...f,
        id: Number(f.id) || 0,
        age: Number(f.age),
        baseSalary: Number(f.baseSalary)
      })
    });
    e.target.reset();
    closeModal('nurseModal');
    showToast(isEdit ? 'Nurse details updated.' : 'Nurse registered.');
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
});

document.getElementById('appointmentForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  const emergency = document.getElementById('apptEmergencyToggle').checked;
  if (!f.patientId) {
    showToast('Please select a patient.', 'error');
    return;
  }
  let timeSlot = '';
  if (!emergency) {
    if (!f.date) {
      showToast('Please choose the appointment date.', 'error');
      return;
    }
    const chk = timeShiftCheck(f.timeInput, f.shift);
    if (!chk.ok) {
      showToast(chk.msg, 'error');
      return;
    }
    timeSlot = formatTimeSlot(f.timeInput);
  }
  try {
    const result = await api('/api/appointments', {
      method: 'POST',
      body: JSON.stringify({
        patientId: Number(f.patientId),
        doctorId: Number(f.doctorId),
        date: f.date || '',
        timeSlot,
        reason: f.reason,
        emergency
      })
    });
    e.target.reset();
    resetPatientCombo();
    closeModal('appointmentModal');
    showToast(emergency ? 'Emergency patient checked in & slip ready!' : 'Appointment booked & Invoice generated!');
    await loadAllData();
    if (result.appointment) {
      openAppointmentSlipModal(result.appointment, result.bill);
      printInvoice(); // the booking button says "Confirm Booking & Print Invoice" - open the print dialog right away
    }
  } catch (err) {
    showToast(err.message, 'error');
  }
});

document.getElementById('recordForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  try {
    await api('/api/patients/record', {
      method: 'POST',
      body: JSON.stringify({ ...f, patientId: Number(f.patientId) })
    });
    const pid = Number(f.patientId);
    e.target.reset();
    showToast('Medical record appended.');
    await loadAllData();
    openEmrModal(pid);
  } catch (err) {
    showToast(err.message, 'error');
  }
});

document.getElementById('billForm').addEventListener('submit', async e => {
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  try {
    await api('/api/bills', {
      method: 'POST',
      body: JSON.stringify({
        ...f,
        patientId: Number(f.patientId),
        consultationFee: Number(f.consultationFee),
        medicineFee: Number(f.medicineFee),
        labFee: Number(f.labFee || 0),
        daysAdmitted: Number(f.daysAdmitted || 1),
        dailyRoomRate: Number(f.dailyRoomRate || 0),
        procedureFee: Number(f.procedureFee || 0)
      })
    });
    e.target.reset();
    closeModal('billModal');
    showToast('Invoice generated.');
    loadAllData();
  } catch (err) {
    showToast(err.message, 'error');
  }
});

// First visit in a browser tab: ask for the security password before anything is shown
if (authToken) {
  document.body.classList.remove('locked');
  loadAllData();
} else {
  showLogin();
}
