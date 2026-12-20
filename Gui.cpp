#include "Gui.h"

#include <cfloat>
#include <cstdio>
#include <cstdlib>

struct LevelStyle {
    const char* name;
    ImU32 fill;
    ImU32 border;
    ImU32 text;
};
const LevelStyle kLevels[6] = {
    {"", 0, 0, 0},
    {"Critical", IM_COL32(252, 235, 235, 255), IM_COL32(226, 75, 74, 255), IM_COL32(121, 31, 31, 255)},
    {"Very urgent", IM_COL32(250, 238, 218, 255), IM_COL32(186, 117, 23, 255), IM_COL32(99, 56, 6, 255)},
    {"Urgent", IM_COL32(240, 239, 236, 255), IM_COL32(176, 174, 167, 255), IM_COL32(31, 31, 30, 255)},
    {"Less urgent", IM_COL32(240, 239, 236, 255), IM_COL32(176, 174, 167, 255), IM_COL32(31, 31, 30, 255)},
    {"Non-urgent", IM_COL32(240, 239, 236, 255), IM_COL32(176, 174, 167, 255), IM_COL32(31, 31, 30, 255)},
};
const ImU32 kLineColor = IM_COL32(176, 174, 167, 255);
const ImU32 kGrey = IM_COL32(107, 106, 102, 255);
const ImVec4 kRed = ImVec4(0.64f, 0.18f, 0.18f, 1.0f);

const float kBoxW = 108;
const float kBoxH = 38;
const float kRowGap = 84;

float placeTree(HeapPicture& pic, const HeapNode<Patient>* node, int parent, float x, float y) {
    int me = (int)pic.boxes.size();
    HeapPicture::Box box;
    box.patient = node->value;
    box.order = node->order;
    box.parent = parent;
    box.pos = ImVec2(x + kBoxW / 2, y);
    pic.boxes.push_back(box);

    if (y + kBoxH / 2 > pic.height) {
        pic.height = y + kBoxH / 2;
    }

    if (node->child == nullptr) {
        return x + kBoxW;
    }

    float right = x - 14;
    int firstChild = -1;
    int lastChild = -1;
    for (const HeapNode<Patient>* c = node->child; c != nullptr; c = c->sibling) {
        int child = (int)pic.boxes.size();
        right = placeTree(pic, c, me, right + 14, y + kRowGap);
        if (firstChild == -1) {
            firstChild = child;
        }
        lastChild = child;
    }

    pic.boxes[me].pos.x = (pic.boxes[firstChild].pos.x + pic.boxes[lastChild].pos.x) / 2;
    return right;
}

void placeHeap(HeapPicture& pic, const BinomialHeap<Patient>& heap) {
    float x = 0;
    if (pic.width > 0) {
        x = pic.width + 80;
    }
    for (const HeapNode<Patient>* root = heap.roots(); root != nullptr; root = root->sibling) {
        pic.width = placeTree(pic, root, -1, x, 24 + kBoxH / 2);
        x = pic.width + 40;
    }
}

ImVec2 toScreen(ImVec2 p, ImVec2 corner, float zoom) {
    return ImVec2(corner.x + p.x * zoom, corner.y + p.y * zoom);
}

bool beginDialog(const char* id, float scale) {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(380 * scale, 0));
    return ImGui::BeginPopupModal(id, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove);
}

bool isWholeNumber(std::string text) {
    if (text.size() == 0) {
        return false;
    }
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    return true;
}

Gui::Gui(std::string dataFile, float scale) {
    dataFile_ = dataFile;
    scale_ = scale;

    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 17 * scale);
    titleFont_ = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisb.ttf", 24 * scale);

    ImGui::StyleColorsLight();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(20, 16);
    style.FramePadding = ImVec2(12, 6);
    style.FrameRounding = 6;
    style.FrameBorderSize = 1;
    style.ScaleAllSizes(scale);

    bool loaded = hospital_.load(dataFile_);
    if (loaded == false) {
        std::string backup = dataFile_ + ".bak";
        std::remove(backup.c_str());
        std::rename(dataFile_.c_str(), backup.c_str());
        hospital_.loadSample();
    }
    refresh(false);
}

void Gui::refresh(bool save) {
    picture_ = HeapPicture();
    sorted_.clear();
    if (hospital_.departments().size() > 0) {
        placeHeap(picture_, hospital_.departments()[selected_]->queue);
        sorted_ = hospital_.sortedPatients(selected_);
    }
    if (save == true) {
        bool saved = hospital_.save(dataFile_);
        saveFailed_ = (saved == false);
    }
}

void Gui::openDialog(const char* id, Patient patient) {
    dialogToOpen_ = id;
    form_ = patient;
    error_ = "";
    name_[0] = '\0';
    age_[0] = '\0';
    condition_[0] = '\0';
}

class StepRecorder : public MergeWatcher<Patient> {
public:
    const BinomialHeap<Patient>* heap = nullptr;
    std::vector<HeapPicture>* steps = nullptr;

    void step(const HeapNode<Patient>* winner, const HeapNode<Patient>* loser) override {
        HeapPicture picture;
        placeHeap(picture, *heap);
        if (winner == nullptr) {
            picture.caption = "Put the trees in one row, smallest first.";
        } else {
            std::string k = std::to_string(loser->order);
            std::string next = std::to_string(winner->order);
            picture.caption = "B" + k + " + B" + k + " = B" + next + ". " + winner->value.name + " is ahead of " +
                              loser->value.name + ", so stays on top.";
            picture.winner = winner->value.arrival;
            picture.loser = loser->value.arrival;
        }
        steps->push_back(picture);
    }
};

void Gui::startMerge(int from) {
    const std::vector<Department*>& depts = hospital_.departments();
    std::string intoName = depts[selected_]->name;
    std::string fromName = depts[from]->name;
    mergeTitle_ = "Merging " + fromName + " into " + intoName;

    HeapPicture before;
    placeHeap(before, depts[selected_]->queue);
    placeHeap(before, depts[from]->queue);
    before.caption = "Two separate heaps: " + intoName + " on the left, " + fromName + " on the right.";
    mergeSteps_.clear();
    mergeSteps_.push_back(before);
    mergeStep_ = 0;

    StepRecorder recorder;
    recorder.heap = &depts[selected_]->queue;
    recorder.steps = &mergeSteps_;
    int links = hospital_.mergeDepartments(selected_, from, &recorder);

    if (from < selected_) {
        selected_--;
    }
    refresh(true);
    mergeSteps_.back().caption +=
        "\nDone. Patients: " + std::to_string(sorted_.size()) + ". Links: " + std::to_string(links) + ".";
}

void Gui::draw() {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("main", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImGui::BeginChild("sidebar", ImVec2(220 * scale_, 0), ImGuiChildFlags_Borders);
    drawSidebar();
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("content");
    if (mergeSteps_.size() > 0) {
        drawMerge();
    } else if (hospital_.departments().size() > 0) {
        drawDepartment();
    }
    ImGui::EndChild();

    if (dialogToOpen_ != nullptr) {
        ImGui::OpenPopup(dialogToOpen_);
        dialogToOpen_ = nullptr;
    }
    drawPatientDialog();
    drawDepartmentDialog();
    drawMergeDialog();
    ImGui::End();
}

void Gui::drawSidebar() {
    ImGui::TextDisabled("Departments");
    const std::vector<Department*>& depts = hospital_.departments();
    for (int i = 0; i < (int)depts.size(); i++) {
        std::string label = std::to_string(depts[i]->queue.size()) + "   " + depts[i]->name + "##" + std::to_string(i);
        bool isSelected = (i == selected_);
        if (ImGui::Selectable(label.c_str(), isSelected)) {
            selected_ = i;
            mergeSteps_.clear();
            refresh(false);
        }
    }
    ImGui::Spacing();
    if (ImGui::Button("+ Add department")) {
        openDialog("department");
    }
}

void Gui::drawDepartment() {
    ImGui::PushFont(titleFont_);
    ImGui::Text("%s", hospital_.departments()[selected_]->name.c_str());
    ImGui::PopFont();

    std::string toggleLabel = "Show list";
    if (showList_ == true) {
        toggleLabel = "Show heap";
    }
    if (ImGui::Button(toggleLabel.c_str())) {
        showList_ = (showList_ == false);
    }
    ImGui::SameLine();
    if (ImGui::Button("Merge")) {
        openDialog("merge");
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Add patient")) {
        openDialog("patient");
    }
    ImGui::Separator();

    ImVec2 area = ImGui::GetContentRegionAvail();
    area.y = area.y - 75 * scale_;
    if (showList_ == true) {
        drawList(area);
    } else {
        drawHeap(picture_, area);
    }

    ImGui::Separator();
    if (saveFailed_ == true) {
        ImGui::TextColored(kRed, "Couldn't save patients.txt");
    } else {
        ImGui::TextDisabled("%d waiting", (int)sorted_.size());
    }
    if (sorted_.size() > 0) {
        Patient next = sorted_[0];
        ImVec4 color = ImGui::ColorConvertU32ToFloat4(kLevels[next.level].text);
        ImGui::TextColored(color, "Next: %s, %s", next.name.c_str(), kLevels[next.level].name);
        ImGui::SameLine();
        if (ImGui::Button("Call patient")) {
            hospital_.callNext(selected_);
            refresh(true);
        }
    }
}

void Gui::drawMerge() {
    ImGui::PushFont(titleFont_);
    ImGui::Text("%s", mergeTitle_.c_str());
    ImGui::PopFont();

    int last = (int)mergeSteps_.size() - 1;
    ImGui::TextDisabled("Step %d of %d", mergeStep_ + 1, last + 1);
    if (mergeStep_ == last) {
        if (ImGui::Button("Done")) {
            mergeSteps_.clear();
            return;
        }
    } else {
        if (ImGui::Button("Next step")) {
            mergeStep_++;
        }
        ImGui::SameLine();
        if (ImGui::Button("Skip")) {
            mergeStep_ = last;
        }
    }
    ImGui::TextWrapped("%s", mergeSteps_[mergeStep_].caption.c_str());
    drawHeap(mergeSteps_[mergeStep_], ImGui::GetContentRegionAvail());
}

void Gui::drawHeap(const HeapPicture& pic, ImVec2 size) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    ImVec2 origin = ImGui::GetCursorScreenPos();

    if (pic.boxes.size() == 0) {
        draw->AddText(ImVec2(origin.x + size.x / 2 - 20 * scale_, origin.y + size.y / 2), kGrey, "Empty");
        ImGui::Dummy(size);
        return;
    }

    float zoom = scale_;
    if (size.x / pic.width < zoom) {
        zoom = size.x / pic.width;
    }
    if (size.y / pic.height < zoom) {
        zoom = size.y / pic.height;
    }
    ImVec2 corner(origin.x + (size.x - pic.width * zoom) / 2, origin.y + (size.y - pic.height * zoom) / 2);

    for (int i = 0; i < (int)pic.boxes.size(); i++) {
        HeapPicture::Box box = pic.boxes[i];
        if (box.parent == -1) {
            continue;
        }
        float thickness = 1.2f * zoom;
        if (box.patient.arrival == pic.loser) {
            thickness = 3.0f * zoom;
        }
        ImVec2 from = toScreen(pic.boxes[box.parent].pos, corner, zoom);
        ImVec2 to = toScreen(box.pos, corner, zoom);
        draw->AddLine(from, to, kLineColor, thickness);
    }

    for (int i = 0; i < (int)pic.boxes.size(); i++) {
        HeapPicture::Box box = pic.boxes[i];
        LevelStyle style = kLevels[box.patient.level];
        ImVec2 centre = toScreen(box.pos, corner, zoom);
        float halfW = kBoxW / 2 * zoom;
        float halfH = kBoxH / 2 * zoom;
        ImVec2 topLeft(centre.x - halfW, centre.y - halfH);
        ImVec2 bottomRight(centre.x + halfW, centre.y + halfH);

        ImGui::SetCursorScreenPos(topLeft);
        ImGui::PushID(box.patient.arrival);
        bool clicked = ImGui::InvisibleButton("box", ImVec2(halfW * 2, halfH * 2));
        bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        if (clicked && mergeSteps_.size() == 0) {
            openDialog("patient", box.patient);
        }

        bool justLinked = (box.patient.arrival == pic.winner || box.patient.arrival == pic.loser);
        float borderWidth = 1.2f * zoom;
        if (justLinked || hovered) {
            borderWidth = 2.5f * zoom;
        }
        draw->AddRectFilled(topLeft, bottomRight, style.fill, halfH);
        draw->AddRect(topLeft, bottomRight, style.border, halfH, 0, borderWidth);

        std::string label = std::to_string(box.patient.level);
        float fontSize = 30 * zoom;
        if (zoom >= 0.6f * scale_) {
            label = label + " - " + box.patient.name;
            fontSize = 15 * zoom;
        }
        ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0, label.c_str());
        float textX = centre.x - textSize.x / 2;
        if (textX < topLeft.x + 8 * zoom) {
            textX = topLeft.x + 8 * zoom;
        }
        ImVec4 clip(topLeft.x + 8 * zoom, topLeft.y, bottomRight.x - 8 * zoom, bottomRight.y);
        draw->AddText(font, fontSize, ImVec2(textX, centre.y - textSize.y / 2), style.text, label.c_str(), nullptr, 0,
                      &clip);

        if (box.parent == -1) {
            std::string order = "B" + std::to_string(box.order);
            float orderSize = 13 * scale_;
            ImVec2 orderText = font->CalcTextSizeA(orderSize, FLT_MAX, 0, order.c_str());
            ImVec2 orderPos(centre.x - orderText.x / 2, topLeft.y - orderText.y - 2 * scale_);
            draw->AddText(font, orderSize, orderPos, kGrey, order.c_str());
        }
    }

    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(size);
}

void Gui::drawList(ImVec2 size) {
    ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("list", 5, flags, size) == false) {
        return;
    }
    ImGui::TableSetupColumn("Arrival");
    ImGui::TableSetupColumn("Name");
    ImGui::TableSetupColumn("Age");
    ImGui::TableSetupColumn("Condition");
    ImGui::TableSetupColumn("Triage level");
    ImGui::TableHeadersRow();

    for (int i = 0; i < (int)sorted_.size(); i++) {
        Patient p = sorted_[i];
        ImGui::TableNextRow();

        ImGui::TableNextColumn();
        std::string number = "#" + std::to_string(p.arrival);
        if (ImGui::Selectable(number.c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
            openDialog("patient", p);
        }
        ImGui::TableNextColumn();
        ImGui::Text("%s", p.name.c_str());
        ImGui::TableNextColumn();
        ImGui::Text("%d", p.age);
        ImGui::TableNextColumn();
        ImGui::Text("%s", p.condition.c_str());
        ImGui::TableNextColumn();
        ImVec4 color = ImGui::ColorConvertU32ToFloat4(kLevels[p.level].text);
        ImGui::TextColored(color, "%d  %s", p.level, kLevels[p.level].name);
    }
    ImGui::EndTable();
}

void Gui::drawPatientDialog() {
    if (beginDialog("patient", scale_) == false) {
        return;
    }
    bool editing = (form_.arrival != 0);

    ImGui::PushFont(titleFont_);
    if (editing) {
        ImGui::Text("%s", form_.name.c_str());
    } else {
        ImGui::Text("Add patient");
    }
    ImGui::PopFont();

    if (editing) {
        ImGui::TextDisabled("%s, age %d", form_.condition.c_str(), form_.age);
    } else {
        if (ImGui::IsWindowAppearing()) {
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::InputText("Name", name_, sizeof(name_));
        ImGui::InputText("Age", age_, sizeof(age_));
        ImGui::InputText("Condition", condition_, sizeof(condition_));
    }

    ImGui::Text("Triage level:");
    for (int level = 1; level <= 5; level++) {
        std::string label = std::to_string(level) + "  " + kLevels[level].name;
        ImGui::RadioButton(label.c_str(), &form_.level, level);
    }
    if (error_ != "") {
        ImGui::TextColored(kRed, "%s", error_.c_str());
    }
    ImGui::Spacing();

    if (ImGui::Button("Cancel")) {
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    std::string actionLabel = "Add";
    if (editing) {
        actionLabel = "Save";
    }
    if (ImGui::Button(actionLabel.c_str())) {
        if (editing) {
            hospital_.setLevel(selected_, form_.arrival, form_.level);
            refresh(true);
            ImGui::CloseCurrentPopup();
        } else {
            std::string name = name_;
            std::string age = age_;
            if (name == "" || isWholeNumber(age) == false || std::atoi(age_) > 130) {
                error_ = "Enter a name, and an age from 0 to 130";
            } else {
                Patient p;
                p.name = name;
                p.age = std::atoi(age_);
                p.condition = condition_;
                p.level = form_.level;
                hospital_.addPatient(selected_, p);
                refresh(true);
                ImGui::CloseCurrentPopup();
            }
        }
    }
    if (editing) {
        ImGui::SameLine();
        if (ImGui::Button("Remove patient")) {
            hospital_.removePatient(selected_, form_.arrival);
            refresh(true);
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::EndPopup();
}

void Gui::drawDepartmentDialog() {
    if (beginDialog("department", scale_) == false) {
        return;
    }
    ImGui::PushFont(titleFont_);
    ImGui::Text("Add department");
    ImGui::PopFont();

    if (ImGui::IsWindowAppearing()) {
        ImGui::SetKeyboardFocusHere();
    }
    ImGui::InputText("Name", name_, sizeof(name_));
    if (error_ != "") {
        ImGui::TextColored(kRed, "%s", error_.c_str());
    }
    ImGui::Spacing();

    if (ImGui::Button("Cancel")) {
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Add")) {
        std::string name = name_;
        bool added = false;
        if (name != "") {
            added = hospital_.addDepartment(name);
        }
        if (added) {
            selected_ = (int)hospital_.departments().size() - 1;
            mergeSteps_.clear();
            refresh(true);
            ImGui::CloseCurrentPopup();
        } else {
            error_ = "Enter a name that isn't already used";
        }
    }
    ImGui::EndPopup();
}

void Gui::drawMergeDialog() {
    if (beginDialog("merge", scale_) == false) {
        return;
    }
    const std::vector<Department*>& depts = hospital_.departments();
    ImGui::PushFont(titleFont_);
    ImGui::Text("Merge departments");
    ImGui::PopFont();
    ImGui::TextWrapped("Choose a department to move into %s.", depts[selected_]->name.c_str());

    int from = -1;
    for (int i = 0; i < (int)depts.size(); i++) {
        if (i == selected_) {
            continue;
        }
        std::string label = depts[i]->name + "##" + std::to_string(i);
        if (ImGui::Button(label.c_str(), ImVec2(-FLT_MIN, 0))) {
            from = i;
        }
    }
    if (ImGui::Button("Cancel", ImVec2(-FLT_MIN, 0))) {
        ImGui::CloseCurrentPopup();
    }
    if (from != -1) {
        ImGui::CloseCurrentPopup();
        startMerge(from);
    }
    ImGui::EndPopup();
}
