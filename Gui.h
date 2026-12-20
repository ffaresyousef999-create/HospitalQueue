#pragma once
#include "Hospital.h"
#include "imgui.h"

#include <string>
#include <vector>

struct HeapPicture {
    struct Box {
        Patient patient;
        int order;
        int parent;
        ImVec2 pos;
    };
    std::vector<Box> boxes;
    float width = 0;
    float height = 0;
    std::string caption;
    int winner = 0;
    int loser = 0;
};

class Gui {
public:
    Gui(std::string dataFile, float scale);
    void draw();

private:
    Hospital hospital_;
    std::string dataFile_;
    float scale_;
    ImFont* titleFont_ = nullptr;
    bool saveFailed_ = false;

    int selected_ = 0;
    bool showList_ = false;
    HeapPicture picture_;
    std::vector<Patient> sorted_;

    std::vector<HeapPicture> mergeSteps_;
    int mergeStep_ = 0;
    std::string mergeTitle_;
// fares ahmed 2504371 
    const char* dialogToOpen_ = nullptr;
    Patient form_;
    char name_[64] = "";
    char age_[4] = "";
    char condition_[96] = "";
    std::string error_;

    void refresh(bool save);
    void openDialog(const char* id, Patient patient = Patient());
    void startMerge(int from);

    void drawSidebar();
    void drawDepartment();
    void drawMerge();
    void drawHeap(const HeapPicture& picture, ImVec2 size);
    void drawList(ImVec2 size);
    void drawPatientDialog();
    void drawDepartmentDialog();
    void drawMergeDialog();
};
