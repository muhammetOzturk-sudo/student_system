# CS3005 Term Project: Student Records, Course Enrollment & Academic Reporting System

A console-based academic management system written in C. It manages student records, course catalogs, enrollments, weighted grade calculations, transcripts, academic reports, and algorithm performance experiments.

## Compilation and Execution
```bash
make
./student_system


Score Range,    Letter Grade,   Grade Points,   Status
90 – 100,       AA,             4.00,           Pass
85 – 89,        BA,             3.50,           Pass
80 – 84,        BB,             3.00,           Pass
75 – 79,        CB,             2.50,           Pass
70 – 74,        CC,             2.00,           Pass
65 – 69,        DC,             1.50,           Pass
60 – 64,        DD,             1.00,           Pass
50 – 59,        FD,             0.50,           Fail
0 – 49,         FF,             0.00,           Fail


Academic Rules

-Default Semester Credit Limit: 30 credits (configurable in settings).
-Incomplete Courses (I): If any assessment component (assignment, midterm, or final) is missing (stored internally as -1.0), the course is marked as Incomplete and excluded from GPA calculations.
-Withdrawn Courses (W): Withdrawn enrollments do not count toward course capacity, semester credit limits, or GPA.
-Failed Courses (FD / FF): Completed failed courses are included in GPA calculations.
-Repeated Courses: Re-enrolling in a previously completed course is disallowed in the core implementation.
-No Eligible Courses: If a student has no completed courses eligible for GPA, the GPA is displayed as N/A.


Data Storage Format(data/sample_database.txt)

# CS3005_DB_V1
SETTINGS|<max_credits_per_semester>
[STUDENTS]
<id>|<full_name>|<department>|<year_of_study>|<email>|<status: 1=active, 0=inactive>
[COURSES]
<code>|<name>|<credits>|<capacity>|<w_assignment>|<w_midterm>|<w_final>
[ENROLLMENTS]
<student_id>|<course_code>|<semester>|<status: 0=enrolled, 1=withdrawn, 2=completed>|<m_assignment>|<m_midterm>|<m_final>


CSV Bulk Student Import Format (data/sample_students.csv)

id,full_name,department,year_of_study,email,status
00101,Ali Veli,Computer Engineering,3,ali.veli@example.edu,1
