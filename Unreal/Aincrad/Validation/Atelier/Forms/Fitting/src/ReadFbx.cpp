#include <fbxsdk.h>
#include <fstream>
#include <vector>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <string>
#include <map>

using namespace fbxsdk;
// Read an animation stack and the node defaults separately. Frame zero is
// usually already posed; it must never be used as a T-pose inverse bind.
void put(std::ofstream& o,const FbxAMatrix& m,double meters){
    auto q=m.GetQ();auto t=m.GetT();
    const float a[]={float(t[0]*meters),float(t[1]*meters),float(t[2]*meters),float(q[0]),float(q[1]),float(q[2]),float(q[3])};
    o.write((const char*)a,sizeof a);
}
int main(int argc,char**argv){
    if(argc!=3)return 1;
    FbxManager* mgr=FbxManager::Create();
    mgr->SetIOSettings(FbxIOSettings::Create(mgr,IOSROOT));
    auto* config=mgr->GetIOSettings();config->SetBoolProp(IMP_FBX_TEXTURE,false);
    config->SetBoolProp(IMP_FBX_MATERIAL,false);config->SetBoolProp(IMP_FBX_EXTRACT_EMBEDDED_DATA,false);
    auto* src=FbxImporter::Create(mgr,"");
    if(!src->Initialize(argv[1],-1,config)){std::cerr<<src->GetStatus().GetErrorString()<<"\n";return 2;}
    auto* scene=FbxScene::Create(mgr,"take");
    if(!src->Import(scene)){std::cerr<<src->GetStatus().GetErrorString()<<"\n";return 3;}
    src->Destroy();
    const auto unit=scene->GetGlobalSettings().GetSystemUnit();
    const double scale=unit.GetScaleFactor()*.01;
    int sg=0;const auto up=scene->GetGlobalSettings().GetAxisSystem().GetUpVector(sg);
    auto mode=scene->GetGlobalSettings().GetTimeMode();
    double srcHz=FbxTime::GetFrameRate(mode);
    if(mode==FbxTime::eCustom)srcHz=scene->GetGlobalSettings().GetCustomFrameRate();
    std::cout<<"fps="<<srcHz<<" unit="<<scale<<" up="<<int(up)<<" sign="<<sg<<" stacks="<<scene->GetSrcObjectCount<FbxAnimStack>()<<" poses="<<scene->GetPoseCount()<<" geometries="<<scene->GetGeometryCount()<<"\n";
    auto* stack=scene->GetSrcObject<FbxAnimStack>(0);
    if(!stack){mgr->Destroy();return 4;}
    scene->SetCurrentAnimationStack(stack);
    auto interval=stack->GetLocalTimeSpan();
    double start=interval.GetStart().GetSecondDouble(),end=interval.GetStop().GetSecondDouble();
    std::vector<FbxNode*> nodes;
    std::map<FbxNode*,int> ids;
    auto walk=[&](auto&& fn,FbxNode* n)->void{
        if(n->GetSkeleton()||std::string(n->GetName()).find("mixamorig")!=std::string::npos){
            ids[n]=int(nodes.size());nodes.push_back(n);
        }
        for(int j=0;j<n->GetChildCount();j++)fn(fn,n->GetChild(j));
    };
    walk(walk,scene->GetRootNode());
    auto* layer=stack->GetMember<FbxAnimLayer>(0);
    std::map<int,int> keyCounts;
    for(auto* n:nodes){
        if(layer){auto* fc=n->LclRotation.GetCurve(layer,FBXSDK_CURVENODE_COMPONENT_X);
        if(fc)keyCounts[fc->KeyGetCount()]++;}
    }
    std::cout<<"take "<<stack->GetName()<<" ["<<start<<","<<end<<"] joints="<<nodes.size()<<" curves=";
    for(auto kv:keyCounts)std::cout<<" "<<kv.first<<"keys*"<<kv.second;
    std::cout<<"\n";
    if(nodes.empty()||nodes.size()>2048||end<=start||end-start>900)return 5;
    FbxAxisSystem::MayaYUp.ConvertScene(scene);
    const int frames=int(std::llround((end-start)*60))+1;
    std::ofstream out(argv[2],std::ios::binary);
    int hdr[]={0x36584246,int(nodes.size()),frames,60};
    out.write((char*)hdr,sizeof(hdr));
    for(auto* n:nodes){
        const auto p=ids.find(n->GetParent());
        int parent=p==ids.end()?-1:p->second;
        std::string name=n->GetName();name=name.substr(name.find_last_of(':')+1);
        int size=int(name.size());
        out.write((char*)&parent,4);out.write((char*)&size,4);out.write(name.data(),size);
        auto m=n->EvaluateGlobalTransform(FBXSDK_TIME_INFINITE,FbxNode::eSourcePivot,false,true);
        auto t=m.GetT();
        std::cout<<name<<" "<<parent<<" rest "<<std::setprecision(4)<<t[0]*scale<<" "<<t[1]*scale<<" "<<t[2]*scale<<"\n";
        put(out,m,scale);
    }
    for(int k=0;k<frames;k++){
        FbxTime t;t.SetSecondDouble(start+k/60.);
        for(auto* n:nodes)put(out,n->EvaluateGlobalTransform(t,FbxNode::eSourcePivot,false,true),scale);
    }
    std::cout<<"sampled="<<frames<<" at 60 fps\n";mgr->Destroy();return out?0:6;
}
