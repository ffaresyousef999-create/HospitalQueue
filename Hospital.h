#pragma once
#include "BinomialHeap.h"

#include <string>
#include <vector>

struct Patient {
    int arrival = 0;
    std::string name;
    int age = 0;
    std::string condition;
    int level = 3;
};

inline bool operator<(const Patient& a, const Patient& b) {
    if (a.level != b.level) {
        return a.level < b.level;
    }
    return a.arrival < b.arrival;
}

inline bool operator==(const Patient& a, const Patient& b) {
    return a.arrival == b.arrival;
}

struct Department {
    std::string name;
    BinomialHeap<Patient> queue;
};

class Hospital {
public:
    Hospital() {}
    ~Hospital();

    Hospital(const Hospital&) = delete;
    Hospital& operator=(const Hospital&) = delete;

    const std::vector<Department*>& departments() const { return departments_; }
    std::vector<Patient> sortedPatients(int dept) const;

    bool addDepartment(std::string name);
    void addPatient(int dept, Patient p);
    Patient callNext(int dept) { return departments_[dept]->queue.extractMin(); }
    void setLevel(int dept, int arrival, int level);
    void removePatient(int dept, int arrival);
    int mergeDepartments(int into, int from, MergeWatcher<Patient>* watcher);

// fares ahmed 2504371 
    bool save(std::string file) const;
    bool load(std::string file);
    void loadSample();

private:
    std::vector<Department*> departments_;
    int nextArrival_ = 1;
};
