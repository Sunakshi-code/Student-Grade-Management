#include <iostream>
#include <vector>
#include <map>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <sstream>
#include <string>
#include <limits>

using namespace std;

// ------------------------- Grade -------------------------
struct Grade {
    string courseCode;
    string courseName;
    double score;
    char letterGrade;
    int attendance;

    Grade() : score(0.0), letterGrade('F'), attendance(0) {}
    Grade(const string& code, const string& name, double s, int att = 100)
        : courseCode(code), courseName(name), score(s), attendance(att) {
        letterGrade = calculateLetterGrade(s);
    }

    static char calculateLetterGrade(double score) {
        if (score >= 90) return 'A';
        if (score >= 80) return 'B';
        if (score >= 70) return 'C';
        if (score >= 60) return 'D';
        return 'F';
    }
};

// ------------------------- Student -------------------------
class Student {
private:
    int id;
    string name;
    string semester;
    vector<Grade> grades;
    map<string,int> attendanceRecords;

public:
    Student() : id(0) {}
    Student(int sid, const string& sname, const string& sem)
        : id(sid), name(sname), semester(sem) {}

    int getId() const { return id; }
    string getName() const { return name; }
    string getFirstCourseName() const {
    if (grades.empty()) return "No Courses";
    return grades[0].courseName;
}

    string getSemester() const { return semester; }

    void addGrade(const Grade& g) {
        grades.push_back(g);
        attendanceRecords[g.courseCode] = g.attendance;
    }

    double calculateGPA() const {
        if (grades.empty()) return 0.0;
        double total = 0.0;
        for (const auto& g : grades) total += g.score;
        return total / grades.size();
    }

    double getAverageAttendance() const {
        if (attendanceRecords.empty()) return 100.0;
        double total = 0.0;
        for (auto& p : attendanceRecords) total += p.second;
        return total / attendanceRecords.size();
    }

    bool isPassed() const { return calculateGPA() >= 60.0; }

    string getTranscript() const {
        stringstream ss;
        ss << "\n=== TRANSCRIPT: " << name << " (ID: " << id << ") ===\n";
        ss << "Semester: " << semester 
           << " | GPA: " << fixed << setprecision(2) << calculateGPA() << "\n";
        ss << "Avg Attendance: " << fixed << setprecision(1)
           << getAverageAttendance() << "%\n\n";

        ss << left << setw(12) << "Course" << setw(20) << "Score"
           << setw(8) << "Grade" << setw(12) << "Attendance" << "\n";
        ss << string(60, '=') << "\n";

        for (auto& g : grades) {
            string att = (attendanceRecords.count(g.courseCode)
                          ? to_string(attendanceRecords.at(g.courseCode)) + "%"
                          : "N/A");

            ss << left << setw(12) << g.courseCode
               << setw(20) << g.score
               << setw(8) << g.letterGrade
               << setw(12) << att << "\n";
        }

        ss << string(60, '=') << "\n";
        ss << (isPassed() ? "STATUS: PASSED\n" : "STATUS: FAILED\n");
        return ss.str();
    }

    void saveToFile(ofstream& ofs) const {
        ofs << "S|" << id << "|" << escape(name) 
            << "|" << escape(semester) << "\n";

        for (const auto& g : grades) {
            int att = attendanceRecords.count(g.courseCode)
                      ? attendanceRecords.at(g.courseCode)
                      : g.attendance;

            ofs << "G|" << id << "|" << g.courseCode 
                << "|" << escape(g.courseName) << "|" 
                << g.score << "|" << att << "\n";
        }
    }

    static Student loadFromDataLines(
        int sid, const string& name, const string& sem,
        const vector<string>& gradeLines)
    {
        Student st(sid, name, sem);

        for (const auto& line : gradeLines) {
            stringstream ss(line);
            string code, name, sscore, satt;

            getline(ss, code, '|');
            getline(ss, name, '|');
            getline(ss, sscore, '|');
            getline(ss, satt);

            st.addGrade(Grade(code, name, stod(sscore), stoi(satt)));
        }
        return st;
    }

    static string escape(const string& in) {
        string out = in;
        replace(out.begin(), out.end(), '|', '/');
        return out;
    }
};

// ------------------------- System -------------------------
class GradeManagementSystem {
private:
    vector<Student> students;
    const string dataFile = "students_data.txt";

    vector<Student>::iterator findStudentItById(int id) {
        return find_if(
            students.begin(), students.end(),
            [id](const Student& s){ return s.getId() == id; });
    }

    bool idExists(int id) {
        return findStudentItById(id) != students.end();
    }

    void loadStudentsFromFile() {
        ifstream ifs(dataFile);
        if (!ifs.is_open()) return;

        string line;
        map<int, vector<string>> gradeMap;
        map<int, pair<string,string>> studentMeta;

        while (getline(ifs, line)) {
            if (line.empty()) continue;

            if (line.rfind("S|",0)==0) {
                string tag, sidStr, name, sem;
                stringstream ss(line);

                getline(ss, tag, '|');
                getline(ss, sidStr, '|');
                getline(ss, name, '|');
                getline(ss, sem);

                studentMeta[stoi(sidStr)] = {name, sem};
            }
            else if (line.rfind("G|",0)==0) {
                string tag, sidStr, code, cname, score, att;
                stringstream ss(line);

                getline(ss, tag, '|');
                getline(ss, sidStr, '|');
                getline(ss, code, '|');
                getline(ss, cname, '|');
                getline(ss, score, '|');
                getline(ss, att);

                gradeMap[stoi(sidStr)].push_back(
                    code + "|" + cname + "|" + score + "|" + att);
            }
        }

        for (auto& kv : studentMeta) {
            int sid = kv.first;
            auto [name, sem] = kv.second;

            students.push_back(
                Student::loadFromDataLines(
                    sid, name, sem,
                    gradeMap.count(sid) ? gradeMap[sid] : vector<string>()
                )
            );
        }
    }

    void saveStudentsToFile() {
        ofstream ofs(dataFile, ios::trunc);
        for (auto& s : students) s.saveToFile(ofs);
    }

public:
    GradeManagementSystem() { loadStudentsFromFile(); }
    ~GradeManagementSystem() { saveStudentsToFile(); }

    void addStudent() {
        int id;
        cout << "Enter Student ID: ";
        cin >> id;

        if (idExists(id)) {
            cout << "This ID already exists!\n";
            return;
        }

        string name, semester;
        cin.ignore();
        cout << "Name: "; getline(cin, name);
        cout << "Semester: "; getline(cin, semester);

        students.emplace_back(id, name, semester);
        cout << "Student added successfully.\n";

        saveStudentsToFile();
    }

    void addGrade() {
        int id;
        cout << "Student ID: ";
        cin >> id;

        auto it = findStudentItById(id);
        if (it == students.end()) {
            cout << "Student not found.\n";
            return;
        }

        string code, name;
        double score;
        int present, total;

        cout << "Course code: "; cin >> code; cin.ignore();
        cout << "Course name: "; getline(cin, name);
        cout << "Score: "; cin >> score;
        cout << "Present Days: "; cin >> present;
        cout << "Total Days: "; cin >> total;

        int att = (total > 0) ? (present * 100) / total : 0;

        it->addGrade(Grade(code, name, score, att));
        cout << "Grade added.\n";

        saveStudentsToFile();
    }

    void searchStudent() {
        int id;
        cout << "Enter ID: ";
        cin >> id;

        auto it = findStudentItById(id);
        if (it != students.end()) cout << it->getTranscript();
        else cout << "Student not found.\n";
    }

    void deleteStudent() {
        int id;
        cout << "Enter ID to delete: ";
        cin >> id;

        auto it = findStudentItById(id);
        if (it == students.end()) {
            cout << "Student not found.\n";
            return;
        }

        students.erase(it);
        cout << "Deleted successfully.\n";
        saveStudentsToFile();
    }

    void listAllStudents() {
    cout << left << setw(8) << "ID"
         << setw(25) << "Name"
         << setw(25) << "Course Name"
         << "Semester\n";

    cout << string(85, '-') << "\n";

    for (auto& s : students) {
        cout << setw(8) << s.getId()
             << setw(25) << s.getName()
             << setw(25) << s.getFirstCourseName()
             << s.getSemester()
             << "\n";
    }
}

void viewAnalytics() {
    if (students.empty()) {
        cout << "\nNo data available for analytics yet.\n";
        return;
    }

    int totalStudents = students.size();
    int totalCourses = 0;
    double gpaSum = 0.0;
    double attendanceSum = 0.0;

    const Student* topStudent = nullptr;
    const Student* lowStudent = nullptr;

    for (auto& s : students) {
        double gpa = s.calculateGPA();
        gpaSum += gpa;
        attendanceSum += s.getAverageAttendance();

        // Count number of courses
        string transcript = s.getTranscript();
        string keyword = "Course";
        totalCourses += count(transcript.begin(), transcript.end(), '\n') - 7;  

        if (!topStudent || gpa > topStudent->calculateGPA())
            topStudent = &s;

        if (!lowStudent || gpa < lowStudent->calculateGPA())
            lowStudent = &s;
    }

    cout << "\n===== ANALYTICS REPORT =====\n";
    cout << "Total Students: " << totalStudents << "\n";
    cout << "Total Courses Entered: " << totalCourses << "\n";
    cout << "Average GPA: " << fixed << setprecision(2) << (gpaSum / totalStudents) << "\n";
    cout << "Average Attendance: " << fixed << setprecision(1)
         << (attendanceSum / totalStudents) << "%\n";

    cout << "\nTop Performer: " << topStudent->getName()
         << " (GPA: " << topStudent->calculateGPA() << ")\n";

    cout << "Lowest Performer: " << lowStudent->getName()
         << " (GPA: " << lowStudent->calculateGPA() << ")\n";

    cout << "============================\n";
}


    void run() {
        while (true) {
            cout << "\n=== STUDENT GRADE MANAGEMENT ===\n";
            cout << "1. Add Student\n";
            cout << "2. Add Grade\n";
            cout << "3. View Transcript\n";
            cout << "4. Search Student\n";
            cout << "5. Delete Student\n";
            cout << "6. List All Students\n";
            cout << "7. View Analytics\n";
            cout << "0. Exit\n";
            cout << "Choice: ";

            int ch;
            cin >> ch;

            switch (ch) {
                case 1: addStudent(); break;
                case 2: addGrade(); break;
                case 3: searchStudent(); break;
                case 4: searchStudent(); break;
                case 5: deleteStudent(); break;
                case 6: listAllStudents(); break;
                case 7: viewAnalytics(); break;
                case 0: cout << "Goodbye!\n"; return;
                default: cout << "Invalid choice.\n";
            }
        }
    }
};

// ------------------------- main -------------------------
int main() {
    GradeManagementSystem sys;
    sys.run();
    return 0;
}
