#include "editor/EditorUI.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include <glm/vec2.hpp>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

#include "graphics/Texture.h"
#include "features/FeatureLineSet.h"
#include "features/LineInterpolator.h"

namespace morph {
namespace {
struct InteractionState {
    int selectedPair = -1;
    int activePanel = -1;
    int activeEndpoint = -1; // 0 = p, 1 = q
    bool creating = false;
    glm::vec2 dragStart{0.0f};
    glm::vec2 dragEnd{0.0f};
};
InteractionState interaction;

ImVec2 fitSize(float availW, float availH, int w, int h) {
    const float scale = std::min(availW / static_cast<float>(w), availH / static_cast<float>(h));
    return ImVec2(w * scale, h * scale);
}
float pointSegmentDistance(const ImVec2& p, const ImVec2& a, const ImVec2& b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float denom = dx * dx + dy * dy;
    const float t = denom > 1e-6f
        ? std::clamp(((p.x-a.x)*dx + (p.y-a.y)*dy) / denom, 0.0f, 1.0f) : 0.0f;
    return std::hypot(p.x - (a.x + t*dx), p.y - (a.y + t*dy));
}
ImVec2 toScreen(const glm::vec2& p, const ImVec2& mn, const ImVec2& mx, int iw, int ih) {
    return ImVec2(mn.x + p.x * (mx.x-mn.x) / iw, mn.y + p.y * (mx.y-mn.y) / ih);
}
glm::vec2 toImage(const ImVec2& p, const ImVec2& mn, const ImVec2& mx, int iw, int ih) {
    return glm::vec2(std::clamp((p.x-mn.x)/(mx.x-mn.x),0.0f,1.0f)*iw,
                     std::clamp((p.y-mn.y)/(mx.y-mn.y),0.0f,1.0f)*ih);
}
void drawLine(ImDrawList* dl, const FeatureLine& line, const ImVec2& mn, const ImVec2& mx,
              int iw, int ih, ImU32 color, bool selected) {
    const ImVec2 p = toScreen(line.p,mn,mx,iw,ih), q = toScreen(line.q,mn,mx,iw,ih);
    dl->AddLine(p,q,color,selected?4.0f:2.5f);
    const ImU32 handle = selected ? IM_COL32(255,235,80,255) : IM_COL32(255,210,70,255);
    dl->AddCircleFilled(p,selected?6.0f:4.0f,handle);
    dl->AddCircleFilled(q,selected?6.0f:4.0f,handle);
}

void imagePanel(const char* id, const char* label, ImTextureID texture, int iw, int ih,
                FeatureLineSet& pairs, int panelIndex, ImU32 color) {
    ImGui::BeginChild(id, ImVec2(0,0), true);
    ImGui::TextUnformatted(label); ImGui::Separator();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const ImVec2 size = fitSize(std::max(20.0f,avail.x),std::max(20.0f,avail.y-22.0f),iw,ih);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX()+(avail.x-size.x)*0.5f);
    ImGui::Image(texture,size,ImVec2(0,1),ImVec2(1,0));
    const ImVec2 mn=ImGui::GetItemRectMin(), mx=ImGui::GetItemRectMax();
    ImDrawList* dl=ImGui::GetWindowDrawList();
    for (std::size_t i=0;i<pairs.size();++i) {
        const FeatureLine& line = panelIndex==0 ? pairs.at(i).source : pairs.at(i).destination;
        drawLine(dl,line,mn,mx,iw,ih,color,static_cast<int>(i)==interaction.selectedPair);
    }

    const bool hovered=ImGui::IsItemHovered();
    const ImVec2 mouse=ImGui::GetIO().MousePos;
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        // Prefer endpoint handles, then line segments. This makes endpoints directly editable.
        float best=12.0f; int hitPair=-1, hitEndpoint=-1;
        for (std::size_t i=0;i<pairs.size();++i) {
            const FeatureLine& line=panelIndex==0?pairs.at(i).source:pairs.at(i).destination;
            const ImVec2 p=toScreen(line.p,mn,mx,iw,ih), q=toScreen(line.q,mn,mx,iw,ih);
            const float dp=std::hypot(mouse.x-p.x,mouse.y-p.y);
            const float dq=std::hypot(mouse.x-q.x,mouse.y-q.y);
            if(dp<best){best=dp;hitPair=static_cast<int>(i);hitEndpoint=0;}
            if(dq<best){best=dq;hitPair=static_cast<int>(i);hitEndpoint=1;}
        }
        if(hitPair>=0) {
            interaction.selectedPair=hitPair; interaction.activePanel=panelIndex;
            interaction.activeEndpoint=hitEndpoint; interaction.creating=false;
        } else {
            float lineBest=8.0f; int lineHit=-1;
            for(std::size_t i=0;i<pairs.size();++i){
                const FeatureLine& line=panelIndex==0?pairs.at(i).source:pairs.at(i).destination;
                const float d=pointSegmentDistance(mouse,toScreen(line.p,mn,mx,iw,ih),toScreen(line.q,mn,mx,iw,ih));
                if(d<lineBest){lineBest=d;lineHit=static_cast<int>(i);}
            }
            if(lineHit>=0){interaction.selectedPair=lineHit;interaction.activePanel=-1;interaction.activeEndpoint=-1;}
            else {interaction.selectedPair=-1;interaction.activePanel=panelIndex;interaction.creating=true;
                  interaction.dragStart=toImage(mouse,mn,mx,iw,ih);interaction.dragEnd=interaction.dragStart;}
        }
    }

    if(interaction.activePanel==panelIndex && interaction.activeEndpoint>=0 && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        if(interaction.selectedPair>=0 && static_cast<std::size_t>(interaction.selectedPair)<pairs.size()) {
            FeatureLinePair pair=pairs.at(static_cast<std::size_t>(interaction.selectedPair));
            FeatureLine& line=panelIndex==0?pair.source:pair.destination;
            if(interaction.activeEndpoint==0) line.p=toImage(mouse,mn,mx,iw,ih); else line.q=toImage(mouse,mn,mx,iw,ih);
            pairs.update(static_cast<std::size_t>(interaction.selectedPair),pair);
        }
    }
    if(interaction.activePanel==panelIndex && interaction.creating && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        interaction.dragEnd=toImage(mouse,mn,mx,iw,ih);
        const ImVec2 p=toScreen(interaction.dragStart,mn,mx,iw,ih), q=toScreen(interaction.dragEnd,mn,mx,iw,ih);
        dl->AddLine(p,q,IM_COL32(255,235,80,255),3.0f); dl->AddCircleFilled(p,5,IM_COL32(255,235,80,255)); dl->AddCircleFilled(q,5,IM_COL32(255,235,80,255));
    }
    if(interaction.activePanel==panelIndex && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        if(interaction.creating) {
            interaction.dragEnd=toImage(mouse,mn,mx,iw,ih);
            FeatureLine line(interaction.dragStart,interaction.dragEnd);
            if(line.length()>=2.0f){
                FeatureLinePair pair;
                if(panelIndex==0){pair.source=line;pair.destination=line;}
                else {pair.source=line;pair.destination=line;}
                pairs.add(pair); interaction.selectedPair=static_cast<int>(pairs.size()-1);
            }
        }
        interaction.activePanel=-1; interaction.activeEndpoint=-1; interaction.creating=false;
    }
    ImGui::EndChild();
}
} // namespace

void EditorUI::initialize(GLFWwindow* window) {
    IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGui::StyleColorsDark();
    ImGuiStyle& s=ImGui::GetStyle();
    s.WindowRounding=7.0f; s.ChildRounding=6.0f; s.FrameRounding=5.0f; s.GrabRounding=5.0f;
    s.WindowPadding=ImVec2(14.0f,12.0f); s.FramePadding=ImVec2(8.0f,5.0f); s.ItemSpacing=ImVec2(9.0f,7.0f);
    ImVec4* c=s.Colors;
    c[ImGuiCol_WindowBg]=ImVec4(0.105f,0.108f,0.115f,1.0f);
    c[ImGuiCol_ChildBg]=ImVec4(0.135f,0.140f,0.150f,1.0f);
    c[ImGuiCol_PopupBg]=ImVec4(0.12f,0.125f,0.135f,0.98f);
    c[ImGuiCol_FrameBg]=ImVec4(0.19f,0.195f,0.205f,1.0f);
    c[ImGuiCol_FrameBgHovered]=ImVec4(0.25f,0.26f,0.275f,1.0f);
    c[ImGuiCol_FrameBgActive]=ImVec4(0.29f,0.30f,0.315f,1.0f);
    c[ImGuiCol_TitleBg]=ImVec4(0.075f,0.078f,0.085f,1.0f);
    c[ImGuiCol_TitleBgActive]=ImVec4(0.095f,0.10f,0.11f,1.0f);
    c[ImGuiCol_Button]=ImVec4(0.22f,0.235f,0.255f,1.0f);
    c[ImGuiCol_ButtonHovered]=ImVec4(0.31f,0.33f,0.355f,1.0f);
    c[ImGuiCol_ButtonActive]=ImVec4(0.36f,0.38f,0.405f,1.0f);
    c[ImGuiCol_Header]=ImVec4(0.23f,0.245f,0.265f,1.0f);
    c[ImGuiCol_HeaderHovered]=ImVec4(0.30f,0.32f,0.345f,1.0f);
    c[ImGuiCol_HeaderActive]=ImVec4(0.34f,0.36f,0.39f,1.0f);
    ImGui_ImplGlfw_InitForOpenGL(window,true); ImGui_ImplOpenGL3_Init("#version 330 core"); initialized_=true;
}
void EditorUI::shutdown(){if(!initialized_)return;ImGui_ImplOpenGL3_Shutdown();ImGui_ImplGlfw_Shutdown();ImGui::DestroyContext();initialized_=false;}
void EditorUI::beginFrame(){if(!initialized_)return;ImGui_ImplOpenGL3_NewFrame();ImGui_ImplGlfw_NewFrame();ImGui::NewFrame();}

void EditorUI::draw(const Texture& a,const Texture& b,unsigned int morphTexture,float& t,bool& show,bool& exportReq,
                    bool& playbackActive,float& playbackSpeed,int& exportFrameCount,
                    bool& exportFeatureOverlay,FeatureLineSet& pairs,
                    std::string& importJsonPath,bool& importRequested,
                    std::string& exportJsonPath,bool& exportLinesRequested,const std::string& status,
                    std::string& imageAPath,std::string& imageBPath,
                    bool& loadARequested,bool& loadBRequested,bool& swapRequested,
                    bool& initializeFacesRequested,bool& exportMediaRequested,
                    int& exportFps,std::string& exportFormat,int& faceDensityIndex,
                    int canvasWidth,int canvasHeight,const glm::vec2& imageAOffset,const glm::vec2& imageBOffset){
    if(!initialized_)return;
    const ImGuiIO& io=ImGui::GetIO(); ImGui::SetNextWindowPos(ImVec2(10,10),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x-20,io.DisplaySize.y-20),ImGuiCond_Always);
    ImGui::Begin("Feature Morphing Studio",nullptr,ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove);
    ImGui::TextDisabled("FEATURE MORPHING STUDIO  /  IMAGE WORKSPACE");
    ImGui::SameLine(); ImGui::Text("Canvas: %d x %d  |  Feature pairs: %d",canvasWidth,canvasHeight,static_cast<int>(pairs.size()));
    static char imageAPathBuffer[1024] = "assets/images/sample.ppm";
    static char imageBPathBuffer[1024] = "assets/images/sample_b.ppm";
    if (std::string(imageAPathBuffer) != imageAPath) std::snprintf(imageAPathBuffer,sizeof(imageAPathBuffer),"%s",imageAPath.c_str());
    if (std::string(imageBPathBuffer) != imageBPath) std::snprintf(imageBPathBuffer,sizeof(imageBPathBuffer),"%s",imageBPath.c_str());
    ImGui::SetNextItemWidth(430.0f); ImGui::InputText("Image A path",imageAPathBuffer,sizeof(imageAPathBuffer));
    imageAPath=imageAPathBuffer; ImGui::SameLine(); if(ImGui::Button("Load A")) loadARequested=true;
    ImGui::SetNextItemWidth(430.0f); ImGui::InputText("Image B path",imageBPathBuffer,sizeof(imageBPathBuffer));
    imageBPath=imageBPathBuffer; ImGui::SameLine(); if(ImGui::Button("Load B")) loadBRequested=true;
    ImGui::SameLine(); if(ImGui::Button("Swap A / B")) swapRequested=true;
    ImGui::TextDisabled("Replacing an image clears feature pairs. Swapping preserves and reverses them.");
    ImGui::Separator();
    ImGui::Text("FEATURE LINES");
    static char importPathBuffer[1024] = "outputs/feature_line_pairs.json";
    if (std::string(importPathBuffer) != importJsonPath) std::snprintf(importPathBuffer,sizeof(importPathBuffer),"%s",importJsonPath.c_str());
    ImGui::SetNextItemWidth(300.0f);
    if (ImGui::InputText("Import JSON",importPathBuffer,sizeof(importPathBuffer))) importJsonPath=importPathBuffer;
    ImGui::SameLine(); if(ImGui::Button("Import lines")) importRequested=true;
    static char exportPathBuffer[1024] = "outputs/feature_line_pairs.json";
    if (std::string(exportPathBuffer) != exportJsonPath) std::snprintf(exportPathBuffer,sizeof(exportPathBuffer),"%s",exportJsonPath.c_str());
    ImGui::SetNextItemWidth(300.0f);
    if (ImGui::InputText("Export JSON",exportPathBuffer,sizeof(exportPathBuffer))) exportJsonPath=exportPathBuffer;
    ImGui::SameLine(); if(ImGui::Button("Export lines")) exportLinesRequested=true;
    ImGui::SameLine(); ImGui::TextDisabled("%s",status.c_str());

    ImGui::Separator();
    ImGui::Text("FACE INITIALIZATION");
    const char* densities[]={"Sparse","Medium","Dense"};
    ImGui::SetNextItemWidth(125.0f); ImGui::Combo("Topology density",&faceDensityIndex,densities,3);
    ImGui::SameLine();
    if(ImGui::Button("Initialize face lines")) initializeFacesRequested=true;
    ImGui::SameLine();
    ImGui::TextDisabled("MediaPipe | one face per image | models/face_landmarker.task");

    ImGui::Separator();
    ImGui::Text("ANIMATION & EXPORT");
    ImGui::SetNextItemWidth(-100.0f); ImGui::SliderFloat("Morph position",&t,0.0f,1.0f,"t = %.3f");
    if(playbackActive){ if(ImGui::Button("Pause")) playbackActive=false; }
    else { if(ImGui::Button("Play")){if(t>=1.0f)t=0.0f;playbackActive=true;} }
    ImGui::SameLine(); if(ImGui::Button("Reset")){t=0.0f;playbackActive=false;}
    ImGui::SameLine(); ImGui::SetNextItemWidth(150.0f); ImGui::SliderFloat("Speed",&playbackSpeed,0.1f,2.0f,"%.1fx");
    ImGui::SameLine(); ImGui::Checkbox("Show feature lines",&show);
    ImGui::SameLine(); ImGui::Checkbox("Lines in export",&exportFeatureOverlay);

    ImGui::SetNextItemWidth(160.0f); ImGui::SliderInt("Export frames",&exportFrameCount,2,240);
    ImGui::SameLine(); if(ImGui::Button("Export PNG sequence")){playbackActive=false;exportReq=true;}
    ImGui::SameLine();
    static const int fpsOptions[]={12,15,24,25,30,48,50,60};
    static const char* fpsLabels[]={"12 FPS","15 FPS","24 FPS","25 FPS","30 FPS","48 FPS","50 FPS","60 FPS"};
    int fpsIndex=4;
    for(int i=0;i<8;++i) if(exportFps==fpsOptions[i]) fpsIndex=i;
    ImGui::SetNextItemWidth(105.0f);
    if(ImGui::Combo("FPS",&fpsIndex,fpsLabels,8)) exportFps=fpsOptions[fpsIndex];
    ImGui::SameLine();
    const char* formats[]={"mp4","gif"}; int formatIndex=exportFormat=="gif"?1:0;
    ImGui::SetNextItemWidth(85.0f); if(ImGui::Combo("Format",&formatIndex,formats,2)) exportFormat=formats[formatIndex];
    ImGui::SameLine(); if(ImGui::Button("Export video")){playbackActive=false;exportMediaRequested=true;}

    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("Selected pair: %s",interaction.selectedPair>=0?std::to_string(interaction.selectedPair+1).c_str():"none");
    ImGui::SameLine();
    const bool hasSelection=interaction.selectedPair>=0&&static_cast<std::size_t>(interaction.selectedPair)<pairs.size();
    if(!hasSelection) ImGui::BeginDisabled();
    if(ImGui::Button("Delete selected pair")&&hasSelection){pairs.remove(static_cast<std::size_t>(interaction.selectedPair));interaction.selectedPair=-1;interaction.activePanel=-1;interaction.activeEndpoint=-1;}
    if(!hasSelection) ImGui::EndDisabled();
    ImGui::SameLine(); ImGui::TextDisabled("Click a line to select; drag an endpoint to edit; drag empty space to add.");
    if(hasSelection&&ImGui::IsKeyPressed(ImGuiKey_Delete)){pairs.remove(static_cast<std::size_t>(interaction.selectedPair));interaction.selectedPair=-1;interaction.activePanel=-1;interaction.activeEndpoint=-1;}
    ImGui::Separator();
    const float panelH=std::max(170.0f,ImGui::GetContentRegionAvail().y-100.0f);
    if(ImGui::BeginTable("editor_panels",3,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_BordersInnerV,ImVec2(0,panelH))){
        ImGui::TableNextColumn();
        imagePanel("panel_a","IMAGE A  /  SOURCE",static_cast<ImTextureID>(a.id()),a.width(),a.height(),pairs,0,IM_COL32(80,210,255,255));
        ImGui::TableNextColumn();
        ImGui::BeginChild("panel_morph",ImVec2(0,0),true); ImGui::TextUnformatted("LIVE MORPH PREVIEW"); ImGui::Separator();
        ImVec2 avail=ImGui::GetContentRegionAvail(),size=fitSize(std::max(20.0f,avail.x),std::max(20.0f,avail.y),canvasWidth,canvasHeight);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX()+(avail.x-size.x)*0.5f);
        ImGui::Image(static_cast<ImTextureID>(morphTexture),size,ImVec2(0,1),ImVec2(1,0));
        if(show){
            const ImVec2 mn=ImGui::GetItemRectMin(),mx=ImGui::GetItemRectMax();
            auto intermediate=LineInterpolator::interpolateAll(pairs.lines(),t);
            for(auto& line:intermediate){line.p+=imageAOffset*(1.0f-t)+imageBOffset*t;line.q+=imageAOffset*(1.0f-t)+imageBOffset*t;}
            ImDrawList* dl=ImGui::GetWindowDrawList();
            for(const auto& line:intermediate){const ImVec2 p0=toScreen(line.p,mn,mx,canvasWidth,canvasHeight),p1=toScreen(line.q,mn,mx,canvasWidth,canvasHeight);dl->AddLine(p0,p1,IM_COL32(80,235,150,230),2.0f);dl->AddCircleFilled(p0,3.5f,IM_COL32(255,235,90,255));dl->AddCircleFilled(p1,3.5f,IM_COL32(255,235,90,255));}
        }
        ImGui::EndChild();
        ImGui::TableNextColumn();
        imagePanel("panel_b","IMAGE B  /  TARGET",static_cast<ImTextureID>(b.id()),b.width(),b.height(),pairs,1,IM_COL32(255,150,90,255));
        ImGui::EndTable();
    }
    ImGui::End();
}
void EditorUI::render(){if(!initialized_)return;ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());}
} // namespace morph
