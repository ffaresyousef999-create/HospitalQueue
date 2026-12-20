#include "Hospital.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <set>

void deleteAll(std::vector<Department*>& depts) {
    for (int i = 0; i < (int)depts.size(); i++) {
        delete depts[i];
    }
    depts.clear();
}

Hospital::~Hospital() {
    deleteAll(departments_);
}

Patient patientNumber(int arrival) {
    Patient key;
    key.arrival = arrival;
    return key;
}

void collect(const HeapNode<Patient>* node, std::vector<Patient>& out) {
    while (node != nullptr) {
        out.push_back(node->value);
        collect(node->child, out);
        node = node->sibling;
    }
}

std::vector<Patient> Hospital::sortedPatients(int dept) const {
    std::vector<Patient> out;
    collect(departments_[dept]->queue.roots(), out);
    std::sort(out.begin(), out.end());
    return out;
}

bool Hospital::addDepartment(std::string name) {
    for (int i = 0; i < (int)departments_.size(); i++) {
        if (departments_[i]->name == name) {
            return false;
        }
    }
    Department* dept = new Department;
    dept->name = name;
    departments_.push_back(dept);
    return true;
}

void Hospital::addPatient(int dept, Patient p) {
    p.arrival = nextArrival_;
    nextArrival_++;
    departments_[dept]->queue.insert(p);
}

void Hospital::setLevel(int dept, int arrival, int level) {
    BinomialHeap<Patient>& queue = departments_[dept]->queue;
    HeapNode<Patient>* node = queue.find(patientNumber(arrival));
    if (node == nullptr) {
        return;
    }

    if (level <= node->value.level) {
        node->value.level = level;
        queue.decreased(node);
    } else {
        Patient p = queue.erase(node);
        p.level = level;
        queue.insert(p);
    }
}

void Hospital::removePatient(int dept, int arrival) {
    HeapNode<Patient>* node = departments_[dept]->queue.find(patientNumber(arrival));
    if (node != nullptr) {
        departments_[dept]->queue.erase(node);
    }
}

int Hospital::mergeDepartments(int into, int from, MergeWatcher<Patient>* watcher) {
    if (into == from) {
        return 0;
    }
    int links = departments_[into]->queue.merge(departments_[from]->queue, watcher);
    delete departments_[from];
    departments_.erase(departments_.begin() + from);
    return links;
}

bool Hospital::save(std::string file) const {
    std::string temp = file + ".tmp";
    std::ofstream out(temp);

    for (int d = 0; d < (int)departments_.size(); d++) {
        out << std::quoted(departments_[d]->name) << ' ' << departments_[d]->queue.size() << '\n';
        std::vector<Patient> patients = sortedPatients(d);
        for (int i = 0; i < (int)patients.size(); i++) {
            Patient p = patients[i];
            out << "  " << p.arrival << ' ' << std::quoted(p.name) << ' ' << p.age << ' '
                << std::quoted(p.condition) << ' ' << p.level << '\n';
        }
    }
    out.close();
    if (out.fail()) {
        return false;
    }

    std::remove(file.c_str());
    int result = std::rename(temp.c_str(), file.c_str());
    return result == 0;
}

bool readDepartments(std::ifstream& in, std::vector<Department*>& loaded, int& nextArrival) {
    std::set<int> seen;

    while (true) {
        std::string name;
        in >> std::quoted(name);
        if (in.fail()) {
            break;
        }
        int patients = 0;
        in >> patients;
        if (in.fail()) {
            return false;
        }
        for (int i = 0; i < (int)loaded.size(); i++) {
            if (loaded[i]->name == name) {
                return false;
            }
        }
        Department* dept = new Department;
        dept->name = name;
        loaded.push_back(dept);

        for (int i = 0; i < patients; i++) {
            Patient p;
            in >> p.arrival >> std::quoted(p.name) >> p.age >> std::quoted(p.condition) >> p.level;
            if (in.fail()) {
                return false;
            }
            if (p.level < 1 || p.level > 5) {
                return false;
            }
            if (p.age < 0 || p.age > 130) {
                return false;
            }
            if (p.arrival < 1) {
                return false;
            }
            if (seen.count(p.arrival) > 0) {
                return false;
            }
            seen.insert(p.arrival);

            if (p.arrival + 1 > nextArrival) {
                nextArrival = p.arrival + 1;
            }
            dept->queue.insert(p);
        }
    }
    return true;
}

// fares ahmed 2504371 
bool Hospital::load(std::string file) {
    std::ifstream in(file);
    if (in.fail()) {
        return false;
    }

    std::vector<Department*> loaded;
    int nextArrival = 1;
    bool fileIsGood = readDepartments(in, loaded, nextArrival);
    if (fileIsGood == false) {
        deleteAll(loaded);
        return false;
    }

    deleteAll(departments_);
    departments_ = loaded;
    nextArrival_ = nextArrival;
    return true;
}

Patient makePatient(std::string name, int age, std::string condition, int level) {
    Patient p;
    p.name = name;
    p.age = age;
    p.condition = condition;
    p.level = level;
    return p;
}

void Hospital::loadSample() {
    addDepartment("ER");
    addDepartment("Cardiology");
    addDepartment("Pediatrics");

    addPatient(0, makePatient("Adam", 34, "Deep cut on arm", 2));
    addPatient(1, makePatient("Mona", 61, "Chest pain", 2));
    addPatient(0, makePatient("Lina", 22, "Sprained ankle", 4));
    addPatient(2, makePatient("Yusuf", 6, "High fever", 2));
    addPatient(0, makePatient("Sara", 47, "Severe bleeding", 1));
    addPatient(2, makePatient("Hana", 9, "Earache", 4));
    addPatient(1, makePatient("Karim", 55, "Irregular heartbeat", 3));
    addPatient(0, makePatient("Nour", 29, "Broken wrist", 3));
    addPatient(2, makePatient("Ziad", 3, "Trouble breathing", 1));
    addPatient(2, makePatient("Salma", 11, "Stomach pain", 3));
    addPatient(1, makePatient("Tarek", 70, "Heart attack", 1));
    addPatient(2, makePatient("Omar", 8, "Rash", 5));
    addPatient(0, makePatient("Rami", 40, "Head injury", 2));
    addPatient(2, makePatient("Laila", 5, "Persistent cough", 3));
}
