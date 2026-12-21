#pragma once

// The two smooth fitting areas never need the very small loops used by the source material.
// Collapse only manifold interior edges. Neighboring hands, joints and the neck stay fixed.
struct Reduction {
    vector<Id> alias;
    vector<Face> triangles;
    vector<bool> patch;
    vector<vector<Id>> oneRing;
    explicit Reduction(const Input& src){
        alias.resize(src.pos.size());std::iota(alias.begin(),alias.end(),0u);
        oneRing.resize(alias.size());
        patch.resize(alias.size());
        for(Id i=0;i<src.pos.size();i++){
            auto p=src.pos[i];
            patch[i]=src.skin[i]&&((p.z>1.074&&p.z<1.232&&p.y<.009&&std::abs(p.x)<.125)||
                      (p.z>.757&&p.z<.902&&std::abs(p.x)<.067&&p.y>-.034&&p.y<.127));
        }
        for(size_t i=0;i<src.tris.size();++i)if(src.slots[i]==11)triangles.push_back(src.tris[i]);
    }
    static bool degenerate(const Face& f){return f[0]==f[1]||f[1]==f[2]||f[2]==f[0];}
    void connect(){
        for(auto& n:oneRing)n.clear();
        for(auto f:triangles)for(int j=0;j<3;j++){
            auto a=f[j],b=f[(j+1)%3];oneRing[a].push_back(b);oneRing[b].push_back(a);
        }
        for(auto& n:oneRing){
            std::sort(n.begin(),n.end());
            n.erase(std::unique(n.begin(),n.end()),n.end());
        }
    }
    bool interior(Id a,Id b){
        unsigned shared=0;
        for(auto j:oneRing[a])if(std::binary_search(oneRing[b].begin(),oneRing[b].end(),j))++shared;
        return shared==2&&oneRing[a].size()>2&&oneRing[b].size()>2;
    }
    void relax(vector<V>& pts,double amount,int passes){
        connect();
        vector<V> tmp(pts);
        for(int k=0;k<passes;++k){
            for(Id i=0;i<pts.size();++i)if(patch[i]&&!oneRing[i].empty()){
                V mean;
                for(auto j:oneRing[i])mean=mean+pts[j];
                tmp[i]=mix(pts[i],mean/oneRing[i].size(),amount);
            }
            tmp.swap(pts);
        }
    }
    size_t pass(vector<V>& pts,double limit){
        connect();
        vector<std::tuple<double,Id,Id>> todo;
        for(Id a=0;a<oneRing.size();a++)if(patch[a]){
            for(auto b:oneRing[a])if(b>a&&patch[b]){
                const double distance=length(pts[a]-pts[b]);
                if(distance<limit)todo.emplace_back(distance,a,b);
            }
        }
        std::sort(todo.begin(),todo.end());
        vector<uint8_t> used(alias.size());size_t count=0;
        for(auto [distance,a,b]:todo){
            (void)distance;
            if(used[a]||used[b]||!interior(a,b))continue;
            pts[a]=mix(pts[a],pts[b],.5);
            alias[b]=a;patch[b]=false;
            for(auto i:{a,b}){used[i]=1;for(auto j:oneRing[i])used[j]=1;}
            count++;
        }
        for(auto& i:alias)while(alias[i]!=i)i=alias[i];
        for(auto& f:triangles)for(auto& i:f)i=alias[i];
        triangles.erase(std::remove_if(triangles.begin(),triangles.end(),degenerate),triangles.end());
        return count;
    }
    void apply(vector<V>& pts,const std::filesystem::path& path){
        for(int i=0;i<96;++i){
           if(!pass(pts,.0019))break;
        }
        relax(pts,.53,6);
        for(int i=0;i<30;++i)if(!pass(pts,.0011))break;
        relax(pts,.4,3);
        std::ofstream out(path,std::ios::binary);
        out.write((char*)alias.data(),alias.size()*sizeof(Id));
        if(!out)throw std::runtime_error("index write");
        std::cout<<"fitting surface: "<<triangles.size()<<" triangles\n";
    }
};
