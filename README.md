**MediAssist**



**AI-Based Healthcare Support System**



\### Overview

MediAssist is a healthcare support system written in C++ and built around Data Structures. It manages patient records and appointments, suggests suitable departments and priorities using predefined rules, and routes patients to the nearest free doctor. It is an educational simulation and is not for clinical use.



The project has two interfaces that share one backend:

\- A web dashboard (run option 1 in the program)

\- A console menu and an automated console demo (options 2 and 3)



\### Features

\- Rule-based triage with explained reasons and red-flag alerts

\- Normal queue for routine patients and a min-heap for urgent patients, with priority aging

\- Patient records looked up by ID (hash table) and by exact name (hash table with chaining)

\- Patient ID index with sorted order and range search (BST)

\- Department referral network with BFS, DFS and nearest free doctor (graph)

\- Doctor roster and workload (linked list)

\- Appointments with double-booking checks (linked list)

\- Treatment history and statistics



\### Data Structures

\- Linked list for Doctors, appointments, treatment history 

\- Queue for Normal patients, first come first served 

\- Min-heap for Urgent patients ordered by priority 

\- Hash table for Patient records by ID, and by name with chaining 

\- Binary search tree for Sorted patient IDs and range search 

\- Graph for Department referrals with BFS, DFS and nearest search 



\### Technologies Used

\- C++ (Visual Studio 2022)

\- HTML, CSS and JavaScript (web dashboard)

\- Git and GitHub



No external libraries are used.



\### How to Run

1\. Open 'MediAssist/MediAssist.sln' in Visual Studio.

2\. Build the project and run it with Ctrl+F5.

3\. Choose '1' for the web dashboard. The browser opens http://localhost:8080 automatically.

4\. Choose '2' for the console menu, or '3' for the automated console demo.



\### Developed by

\- Uswa Abdullah (25F-0033)

\- Maila Mirza (25F-0015)



\### Project Category

Data Structures - Semester Project

