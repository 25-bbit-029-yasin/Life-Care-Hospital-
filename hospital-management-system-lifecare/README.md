# Life Care Hospital HMS — Complete C++17 OOP Hospital Management System (with Real-Time Web UI)

A complete Object-Oriented Programming (OOP) C++17 Hospital Management System featuring an **embedded WinSock HTTP/REST server** written in C++ that serves a **live browser dashboard** at `http://localhost:8080` with real-time file persistence.

## Project Structure

```text
hospital-management-system/
├── include/
│   ├── HospitalException.h   # Custom exception class (std::runtime_error)
│   ├── Person.h              # Abstract Base Class (pure virtual functions)
│   ├── MedicalStaff.h        # Intermediate class (Person -> MedicalStaff)
│   ├── Doctor.h              # Multilevel inheritance (Person -> MedicalStaff -> Doctor)
│   ├── Nurse.h               # Hierarchical under MedicalStaff
│   ├── Patient.h             # Hierarchical under Person + MedicalRecord composition
│   ├── Appointment.h         # Patient-Doctor scheduling & operator==
│   ├── Billing.h             # Billable interface + OutpatientBill & InpatientBill
│   ├── Hospital.h            # Facade controller, templates, overloaded search, file I/O
│   ├── HttpServer.h          # Embedded WinSock HTTP/1.1 REST & static file server
│   └── JsonHelper.h          # Zero-dependency JSON serializer & parser
├── src/                      # C++17 implementations + main.cpp
├── web/                      # Real-time frontend (index.html, styles.css, app.js)
├── tests/test_hms.cpp        # Automated C++ OOP unit & persistence tests
├── data/                     # Auto-generated persistent records (*.txt)
├── build.bat                 # One-click Windows build script
└── PRESENTATION_GUIDE.md     # Class diagram & teacher viva talking points
```

## Latest updates

- **App login:** the first screen asks for the security password (default `Fitoor@Admin2026!`). The password is checked by the C++ server and stored as a salted SHA-256 hash in `data/app_auth.txt`; every `/api/*` request needs the login token. Use **Change password** and **Lock app** at the bottom of the sidebar. To reset a forgotten password, delete `data/app_auth.txt`.
- **OOP Inspector page removed** from the web UI (the `/api/people` polymorphic endpoint is still in the backend).
- **Edit buttons** on every doctor (next to *Mark Busy* and *Remove*) and every nurse (next to *Remove*). New API: `PUT /api/doctors`, `PUT /api/nurses`, `DELETE /api/nurses`.
- **Two shifts only:** Morning (08:00 AM - 08:00 PM) and Night (08:00 PM - 08:00 AM). Old saved *Evening* records load as Morning.
- **Book Appointment:** the patient dropdown has its own search bar; the appointment time is typed by the user and checked against the chosen shift.
- **Dashboard cards** (Patients, Medical Staff, Appointments, Collected Revenue) have Daily / Monthly / Yearly views and a Reset button (reset only restarts the counter, records are never deleted; *Undo reset* brings it back).
- **Hospital logo** (Life Care emblem: heart with medical cross, transparent background) is used in the sidebar, invoices and as the browser-tab icon.

## Build & Run (Windows / MSYS2 g++)

> The C++ code changed, so `hms_server.exe` must be rebuilt: run `build.bat` (or just `run.bat`, which builds when the exe is missing).

```bat
build.bat
hms_server.exe
```

Then open **http://localhost:8080** in any browser (Chrome, Edge, Firefox).

## Run Automated OOP Tests

```bat
g++ -std=c++17 -Wall -Wextra -Iinclude src\Person.cpp src\MedicalStaff.cpp src\Doctor.cpp src\Nurse.cpp src\Patient.cpp src\Appointment.cpp src\Billing.cpp src\Hospital.cpp src\HttpServer.cpp tests\test_hms.cpp -lws2_32 -o test_hms.exe
test_hms.exe
```

## OOP Concepts Demonstrated

1. **Abstraction**: `Person` and `Billable` are abstract classes with pure virtual methods (`getRole()`, `displayProfile()`, `calculateSubtotal()`, `toJson()`).
2. **Encapsulation**: Protected/private data members validated by setters throwing `HospitalException`.
3. **Multilevel Inheritance**: `Person` → `MedicalStaff` → `Doctor` (and `Nurse`).
4. **Hierarchical Inheritance**: `Patient` and `MedicalStaff` both inherit from `Person`; `OutpatientBill` and `InpatientBill` inherit from `Billable`.
5. **Runtime Polymorphism**: `std::vector<const Person*>` in `/api/people` and `std::vector<std::unique_ptr<Billable>>` in billing.
6. **Compile-time Polymorphism**: Function overloading (`Hospital::findPatients(int)` vs `Hospital::findPatients(const std::string&)`) and operator overloading (`Person::operator==`, `Appointment::operator==`, `Billable::operator+`, `operator<<`).
7. **Composition**: `Patient` owns `std::vector<MedicalRecord>` (EMR history).
8. **Templates & Static Members**: `Hospital::findEntityById<T>()` and static counters (`Patient::getTotalPatients()`, `Doctor::getTotalDoctors()`, `Nurse::getTotalNurses()`).
9. **Exception Handling & File Persistence**: Custom `HospitalException` caught cleanly in HTTP handlers + disk persistence in `data/*.txt`.


## Passwords (two separate gates)
- **App login** (opens the whole app): default `Fitoor@Admin2026!` – change from the sidebar ("Change login password"). Stored hashed in `data/app_auth.txt`.
- **Doctors & Nurses page**: default `Ptut@Hospital2026!` – change from inside that page ("Change Doctors & Nurses password"). Stored hashed in `data/staff_auth.txt`. Adding/editing/removing doctors and nurses is also enforced on the server with this password.
- Forgot a password? Delete the matching file in `data/` to restore its default.
