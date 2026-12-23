#include "../include/Hospital.h"
#include "../include/HospitalException.h"
#include "../include/HttpServer.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <iostream>
#include <memory>
#include <vector>

namespace fs = std::filesystem;

int main() {
    const std::string testDataDir = "test_data_tmp";
    fs::remove_all(testDataDir);

    std::cout << "Running Updated Hospital Management System OOP & HTTP Tests...\n";

    // 1. Test Inheritance, Polymorphism, Static Counters, CNIC & Phone formatting
    {
        std::vector<std::unique_ptr<Person>> people;
        people.push_back(std::make_unique<Doctor>(
            1, "Sara Khan", 36, "Female", "03001112223", "3520212345671",
            "Cardiology", 220000, "Cardiologist", 2500.0, "Morning", 101, true));
        people.push_back(std::make_unique<Nurse>(
            2, "Bilal Raza", 28, "Male", "0301-2223334", "35202-2345678-1",
            "Cardiology", 80000, "Morning", "ICU-1"));
        people.push_back(std::make_unique<Patient>(
            3, "Zain Ali", 24, "Male", "03023334445", "3520234567891",
            "", "Chest tightness", false, 0));

        assert(people[0]->getRole() == "Doctor");
        assert(people[0]->getPhone() == "0300-1112223");
        assert(people[0]->getCnic() == "35202-1234567-1");
        assert(people[1]->getRole() == "Nurse");
        assert(people[2]->getRole() == "Patient");
        assert(dynamic_cast<Patient*>(people[2].get())->getBloodGroup() == "Not Specified");
        assert(Doctor::getTotalDoctors() == 1);
        assert(Nurse::getTotalNurses() == 1);
        assert(Patient::getTotalPatients() == 1);
    }
    assert(Doctor::getTotalDoctors() == 0);
    assert(Nurse::getTotalNurses() == 0);
    assert(Patient::getTotalPatients() == 0);

    // 2. Test Pakistan CNIC (13 digits) & Phone (11 digits) strict validation
    {
        bool badCnicShort = false;
        try {
            Patient p(10, "A", 20, "Male", "03001234567", "352021234567", "", "Fever");
        } catch (const HospitalException&) { badCnicShort = true; }
        assert(badCnicShort);

        bool badCnicLong = false;
        try {
            Patient p(11, "A", 20, "Male", "03001234567", "35202123456719", "", "Fever");
        } catch (const HospitalException&) { badCnicLong = true; }
        assert(badCnicLong);

        bool badPhoneShort = false;
        try {
            Patient p(12, "A", 20, "Male", "0300123456", "3520212345671", "", "Fever");
        } catch (const HospitalException&) { badPhoneShort = true; }
        assert(badPhoneShort);

        bool badPhoneLong = false;
        try {
            Patient p(13, "A", 20, "Male", "030012345678", "3520212345671", "", "Fever");
        } catch (const HospitalException&) { badPhoneLong = true; }
        assert(badPhoneLong);
    }

    // 3. Test Shift Inference, Disease Routing, Auto-Invoice & HTTP Dispatch
    {
        assert(Hospital::inferShiftFromTimeSlot("12:00 PM") == "Morning");
        assert(Hospital::inferShiftFromTimeSlot("04:00 PM") == "Morning"); // Morning shift runs 08:00 AM - 08:00 PM
        assert(Hospital::inferShiftFromTimeSlot("07:59 PM") == "Morning");
        assert(Hospital::inferShiftFromTimeSlot("09:00 PM") == "Night");
        assert(Hospital::inferShiftFromTimeSlot("03:15 AM") == "Night");
        assert(Hospital::inferShiftFromTimeSlot("08:00 AM") == "Morning");
        assert(Hospital::inferDepartmentFromDisease("Chest tightness & arrhythmia") == "Cardiology");

        Hospital h("Test Teaching Hospital", testDataDir);
        HttpServer server(h, "web", 8080);

        // Static file dispatch check (Life Care Hospital branding + Life Care logo)
        HttpRequest homeReq{"GET", "/", {}, {}, ""};
        HttpResponse homeRes = server.dispatch(homeReq);
        assert(homeRes.statusCode == 200);
        assert(homeRes.body.find("Life Care Hospital") != std::string::npos);
        assert(homeRes.body.find("lifecare-logo.svg") != std::string::npos);

        HttpRequest logoReq{"GET", "/lifecare-logo.svg", {}, {}, ""};
        assert(server.dispatch(logoReq).statusCode == 200);

        // The whole API is password protected: every call without the login token is refused
        HttpRequest docReq{
            "POST", "/api/doctors", {}, {},
            R"({"name":"Kamran Qureshi","age":41,"gender":"Male","phone":"03215551234","cnic":"3520212345671","department":"Dermatology","baseSalary":210000,"specialization":"Dermatologist","consultationFee":2000,"shift":"Night","roomNumber":108,"available":true})"
        };
        assert(server.dispatch(docReq).statusCode == 401);

        HttpRequest wrongPw{"POST", "/api/auth/login", {}, {}, R"({"password":"wrong"})"};
        assert(server.dispatch(wrongPw).statusCode == 401);
        HttpRequest rightPw{"POST", "/api/auth/login", {}, {}, R"({"password":"Fitoor@Admin2026!"})"};
        HttpResponse unlockRes = server.dispatch(rightPw);
        assert(unlockRes.statusCode == 200);
        size_t tp = unlockRes.body.find("\"token\":\"");
        assert(tp != std::string::npos);
        tp += 9;
        const std::string token = unlockRes.body.substr(tp, unlockRes.body.find('"', tp) - tp);
        assert(token.size() >= 16);
        std::map<std::string, std::string> auth{{"x-auth-token", token}};
        std::string token2;

        // Change password: wrong current / too short / unlocked-only; old token dies, old password dies
        HttpRequest chgNoAuth{"POST", "/api/auth/password", {}, {}, R"({"currentPassword":"Fitoor@Admin2026!","newPassword":"NewPass#2027"})"};
        assert(server.dispatch(chgNoAuth).statusCode == 401);
        HttpRequest chgBad{"POST", "/api/auth/password", {}, auth, R"({"currentPassword":"nope","newPassword":"NewPass#2027"})"};
        assert(server.dispatch(chgBad).statusCode == 400);
        HttpRequest chgShort{"POST", "/api/auth/password", {}, auth, R"({"currentPassword":"Fitoor@Admin2026!","newPassword":"short"})"};
        assert(server.dispatch(chgShort).statusCode == 400);
        HttpRequest chgOk{"POST", "/api/auth/password", {}, auth, R"({"currentPassword":"Fitoor@Admin2026!","newPassword":"NewPass#2027"})"};
        HttpResponse chgRes = server.dispatch(chgOk);
        assert(chgRes.statusCode == 200);
        assert(server.dispatch(HttpRequest{"POST", "/api/doctors", {}, auth, "{}"}).statusCode == 401); // old token invalid
        assert(server.dispatch(rightPw).statusCode == 401);                                           // old password invalid
        HttpRequest newPw{"POST", "/api/auth/login", {}, {}, R"({"password":"NewPass#2027"})"};
        HttpResponse newPwRes = server.dispatch(newPw);
        assert(newPwRes.statusCode == 200);
        { // a restarted server must remember the new password (stored hashed, not in clear text)
            HttpServer again(h, "web", 8081);
            assert(again.dispatch(newPw).statusCode == 200);
            assert(again.dispatch(rightPw).statusCode == 401);
            std::ifstream f(testDataDir + "/app_auth.txt"); std::string l; std::getline(f, l);
            assert(l.find("NewPass") == std::string::npos && l.size() > 70);
        }
        { size_t p2 = newPwRes.body.find("\"token\":\""); p2 += 9;
          token2 = newPwRes.body.substr(p2, newPwRes.body.find('"', p2) - p2); }
        auth = {{"x-auth-token", token2}};
        // Second gate: Doctors & Nurses password (separate from the app login)
        {
            HttpRequest noStaff{"POST", "/api/doctors", {}, auth, "{}"};
            assert(server.dispatch(noStaff).statusCode == 403);              // app login alone is not enough to change staff
            assert(server.dispatch(HttpRequest{"POST", "/api/staff/unlock", {}, auth, R"({"password":"bad"})"}).statusCode == 401);
            HttpResponse su = server.dispatch(HttpRequest{"POST", "/api/staff/unlock", {}, auth, R"({"password":"Ptut@Hospital2026!"})"});
            assert(su.statusCode == 200);
            size_t sp = su.body.find("\"staffToken\":\""); assert(sp != std::string::npos); sp += 14;
            std::string st = su.body.substr(sp, su.body.find('"', sp) - sp);
            assert(st.size() >= 16);
            auth["x-staff-token"] = st;
            // change staff password: wrong current / ok; old staff token dies, restart remembers hashed value
            assert(server.dispatch(HttpRequest{"POST", "/api/staff/password", {}, auth, R"({"currentPassword":"x","newPassword":"StaffNew#2027"})"}).statusCode == 400);
            HttpResponse sc = server.dispatch(HttpRequest{"POST", "/api/staff/password", {}, auth, R"({"currentPassword":"Ptut@Hospital2026!","newPassword":"StaffNew#2027"})"});
            assert(sc.statusCode == 200);
            assert(server.dispatch(HttpRequest{"POST", "/api/doctors", {}, auth, "{}"}).statusCode == 403); // old staff token invalid
            assert(server.dispatch(HttpRequest{"POST", "/api/staff/unlock", {}, auth, R"({"password":"Ptut@Hospital2026!"})"}).statusCode == 401);
            { HttpServer again(h, "web", 8082);
              HttpResponse lg = again.dispatch(newPw); size_t q = lg.body.find("\"token\":\""); q += 9;
              std::map<std::string, std::string> a2{{"x-auth-token", lg.body.substr(q, lg.body.find('"', q) - q)}};
              assert(again.dispatch(HttpRequest{"POST", "/api/staff/unlock", {}, a2, R"({"password":"StaffNew#2027"})"}).statusCode == 200);
              std::ifstream f(testDataDir + "/staff_auth.txt"); std::string l; std::getline(f, l);
              assert(l.find("StaffNew") == std::string::npos && l.size() > 70); }
            size_t sp2 = sc.body.find("\"staffToken\":\""); sp2 += 14;
            auth["x-staff-token"] = sc.body.substr(sp2, sc.body.find('"', sp2) - sp2);
        }
        docReq.headers = auth;
        // Even reading data needs the token; with it, reading works
        assert(server.dispatch(HttpRequest{"GET", "/api/doctors", {}, {}, ""}).statusCode == 401);
        assert(server.dispatch(HttpRequest{"GET", "/api/stats", {}, {}, ""}).statusCode == 401);
        auto authed = [&](HttpRequest r) { r.headers = auth; return server.dispatch(r); };
        assert(authed(HttpRequest{"GET", "/api/doctors", {}, {}, ""}).statusCode == 200);

        // Add Doctor with department, CNIC, shift, roomNumber (with token)
        docReq.headers = auth;
        HttpResponse docRes = authed(docReq);
        assert(docRes.statusCode == 201);
        assert(docRes.body.find("\"roomNumber\":108") != std::string::npos);
        assert(docRes.body.find("\"shift\":\"Night\"") != std::string::npos);
        assert(docRes.body.find("\"registeredDate\":\"") != std::string::npos);

        // Only Morning / Night exist; any other shift name is rejected
        HttpRequest badShift{
            "POST", "/api/doctors", {}, auth,
            R"({"name":"Bad Shift","age":41,"gender":"Male","phone":"03215551299","cnic":"3520212345699","department":"Dermatology","baseSalary":1,"specialization":"X","consultationFee":1,"shift":"Midnight","roomNumber":109})"
        };
        assert(authed(badShift).statusCode == 400);

        // Edit doctor (PUT) -> values change, availability is kept
        HttpRequest editDoc{
            "PUT", "/api/doctors", {}, auth,
            R"({"id":2008,"name":"Kamran Q Edited","age":42,"gender":"Male","phone":"03215550000","cnic":"3520212345671","department":"Dermatology","baseSalary":220000,"specialization":"Senior Dermatologist","consultationFee":2500,"shift":"Morning","roomNumber":110})"
        };
        HttpResponse editDocRes = authed(editDoc);
        assert(editDocRes.statusCode == 200);
        assert(editDocRes.body.find("Kamran Q Edited") != std::string::npos);
        assert(editDocRes.body.find("\"phone\":\"0321-5550000\"") != std::string::npos);
        assert(editDocRes.body.find("\"shift\":\"Morning\"") != std::string::npos);
        // Invalid edit must not half-apply
        HttpRequest badEdit{
            "PUT", "/api/doctors", {}, auth,
            R"({"id":2008,"name":"Should Not Stick","age":42,"gender":"Male","phone":"123","cnic":"3520212345671","department":"Dermatology","baseSalary":1,"specialization":"X","consultationFee":1,"shift":"Morning","roomNumber":110})"
        };
        assert(authed(badEdit).statusCode == 400);
        HttpResponse docsAfter = authed(HttpRequest{"GET", "/api/doctors", {}, {}, ""});
        assert(docsAfter.body.find("Should Not Stick") == std::string::npos);
        assert(docsAfter.body.find("Kamran Q Edited") != std::string::npos);

        // Nurse: edit then remove
        HttpRequest editNurse{
            "PUT", "/api/nurses", {}, auth,
            R"({"id":3001,"name":"Sana F Edited","age":30,"gender":"Female","phone":"03129911004","cnic":"3520288990012","department":"Cardiology","baseSalary":90000,"shift":"Night","assignedWard":"ICU-Ward B"})"
        };
        HttpResponse editNurseRes = authed(editNurse);
        assert(editNurseRes.statusCode == 200);
        assert(editNurseRes.body.find("ICU-Ward B") != std::string::npos);
        HttpRequest delNurseNoAuth{"DELETE", "/api/nurses", {{"id", "3002"}}, {}, ""};
        assert(server.dispatch(delNurseNoAuth).statusCode == 401);
        HttpRequest delNurse{"DELETE", "/api/nurses", {{"id", "3002"}}, auth, ""};
        assert(authed(delNurse).statusCode == 200);
        assert(authed(delNurse).statusCode == 404);

        // Explicit shift choice (Morning / Night) overrides the time-based guess
        HttpRequest nightRec{
            "GET", "/api/appointments/recommend",
            {{"patientId", "1001"}, {"timeSlot", "10:00 AM"}, {"shift", "Night"}}, {}, ""
        };
        assert(authed(nightRec).body.find("\"inferredShift\":\"Night\"") != std::string::npos);

        // Add Patient without bloodGroup (optional), valid 11-digit phone & 13-digit CNIC
        HttpRequest patReq{
            "POST", "/api/patients", {}, {},
            R"({"name":"Salman Butt","age":32,"gender":"Male","phone":"03001234567","cnic":"3520298765431","bloodGroup":"","primarySymptom":"Chest pain","admitted":false,"assignedRoom":0})"
        };
        HttpResponse patRes = authed(patReq);
        assert(patRes.statusCode == 201);
        assert(patRes.body.find("\"bloodGroup\":\"Not Specified\"") != std::string::npos);
        assert(patRes.body.find("\"cnic\":\"35202-9876543-1\"") != std::string::npos);

        // Reject invalid phone length (10 digits) -> 400
        HttpRequest badPatReq{
            "POST", "/api/patients", {}, {},
            R"({"name":"Invalid","age":20,"gender":"Male","phone":"0300123456","cnic":"3520298765431","bloodGroup":"","primarySymptom":"Fever"})"
        };
        assert(authed(badPatReq).statusCode == 400);

        // Recommend doctor for 12:00 PM (Morning) + Chest pain (Cardiology)
        HttpRequest recReq{
            "GET", "/api/appointments/recommend",
            {{"patientId", "1005"}, {"timeSlot", "12:00 PM"}}, {}, ""
        };
        HttpResponse recRes = authed(recReq);
        assert(recRes.statusCode == 200);
        assert(recRes.body.find("\"inferredShift\":\"Morning\"") != std::string::npos);
        assert(recRes.body.find("\"inferredDepartment\":\"Cardiology\"") != std::string::npos);
        assert(recRes.body.find("\"recommendedDoctorId\":2001") != std::string::npos);

        // Book appointment -> returns appointment + auto-generated consultation bill
        HttpRequest apptReq{
            "POST", "/api/appointments", {}, {},
            R"({"patientId":1005,"doctorId":2001,"date":"2026-12-15","timeSlot":"12:00 PM","reason":"Chest pain"})"
        };
        HttpResponse apptRes = authed(apptReq);
        assert(apptRes.statusCode == 201);
        assert(apptRes.body.find("\"doctorRoom\":101") != std::string::npos);
        assert(apptRes.body.find("\"billId\":") != std::string::npos);
        assert(apptRes.body.find("\"total\":2625.00") != std::string::npos);

        // Emergency walk-in booking (without date or timeSlot)
        HttpRequest emgRecReq{
            "GET", "/api/appointments/recommend",
            {{"patientId", "1005"}, {"emergency", "true"}}, {}, ""
        };
        HttpResponse emgRecRes = authed(emgRecReq);
        assert(emgRecRes.statusCode == 200);
        assert(emgRecRes.body.find("\"inferredDepartment\":\"Emergency\"") != std::string::npos);

        HttpRequest emgApptReq{
            "POST", "/api/appointments", {}, {},
            R"({"patientId":1005,"doctorId":2007,"reason":"Acute chest pain","emergency":true})"
        };
        HttpResponse emgApptRes = authed(emgApptReq);
        assert(emgApptRes.statusCode == 201);
        assert(emgApptRes.body.find("EMERGENCY (Immediate)") != std::string::npos);
    }

    // 4. Reload from disk and verify persistence
    {
        Hospital reloaded("Test Teaching Hospital", testDataDir);
        auto found = reloaded.findPatients("Salman Butt");
        assert(found.size() == 1);
        assert(found[0]->getCnic() == "35202-9876543-1");
        assert(found[0]->getBloodGroup() == "Not Specified");
        assert(found[0]->getRegisteredDate().size() == 10);
    }

    // 5. Legacy files without the registeredDate column and with the old "Evening" shift still load
    {
        const std::string legacyDir = "test_data_legacy_tmp";
        fs::remove_all(legacyDir);
        fs::create_directories(legacyDir);
        { std::ofstream o(legacyDir + "/patients.txt");
          o << "1001|Old Patient|30|Male|0300-1112223|35202-1234567-1|O+|Fever|0|0|\n"; }
        { std::ofstream o(legacyDir + "/doctors.txt");
          o << "2001|Old Doc|40|Male|0300-1112223|35202-1234567-1|Cardiology|1000|Cardiologist|500|Evening|101|1\n"; }
        { std::ofstream o(legacyDir + "/nurses.txt");
          o << "3001|Old Nurse|30|Female|0300-1112223|35202-1234567-1|Cardiology|1000|Evening|Ward A\n"; }
        Hospital legacy("Legacy Hospital", legacyDir);
        std::string docs = legacy.getDoctorsJson();
        assert(docs.find("\"shift\":\"Morning\"") != std::string::npos);
        assert(docs.find("Old Doc") != std::string::npos);
        assert(legacy.getNursesJson().find("Old Nurse") != std::string::npos);
        assert(legacy.getPatientsJson().find("\"registeredDate\":\"") != std::string::npos);
        fs::remove_all(legacyDir);
    }

    fs::remove_all(testDataDir);
    std::cout << "ALL_UPDATED_HMS_AND_HTTP_TESTS_PASSED\n";
    return 0;
}
