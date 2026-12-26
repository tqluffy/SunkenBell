#include "paint.hpp"
#include <windows.h>
#include <wincodec.h>
#include <array>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <vector>
#include <string>
#include <iostream>

void nativeFiles();
void windowSmoke(const std::filesystem::path& exe);
void audioSmoke();
using namespace tide;
namespace fs=std::filesystem;
namespace {
using Clock=std::chrono::steady_clock;
struct PNG {
    IWICImagingFactory* fn=nullptr;
    PNG(){
        CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&fn));
    }
    ~PNG(){if(fn)fn->Release();CoUninitialize();}
    bool write(const fs::path& path,const Canvas& c,int zoom){
        IWICStream* stream=nullptr;
        IWICBitmapEncoder* encoder=nullptr;
        IWICBitmapFrameEncode* frame=nullptr;
        WICPixelFormatGUID pixel=GUID_WICPixelFormat32bppBGRA;
        int w=W*zoom,h=H*zoom;
        std::vector<Ink> bitmap(w*h);
        for(int j=0;j<h;j++)for(int i=0;i<w;i++)bitmap[j*w+i]=0xff000000u|c.at(i/zoom,j/zoom);
        bool ok=fn&&SUCCEEDED(fn->CreateStream(&stream))
            &&SUCCEEDED(stream->InitializeFromFilename(path.c_str(),GENERIC_WRITE))
            &&SUCCEEDED(fn->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder))
            &&SUCCEEDED(encoder->Initialize(stream,WICBitmapEncoderNoCache))
            &&SUCCEEDED(encoder->CreateNewFrame(&frame,nullptr))
            &&SUCCEEDED(frame->Initialize(nullptr))&&SUCCEEDED(frame->SetSize(w,h))
            &&SUCCEEDED(frame->SetPixelFormat(&pixel))&&pixel==GUID_WICPixelFormat32bppBGRA
            &&SUCCEEDED(frame->WritePixels(h,w*4,w*h*4,reinterpret_cast<BYTE*>(bitmap.data())))
            &&SUCCEEDED(frame->Commit())&&SUCCEEDED(encoder->Commit());
        if(frame)frame->Release();if(encoder)encoder->Release();if(stream)stream->Release();
        if(!ok)std::wcerr<<L"Could not export "<<path<<L"\n";
        return ok;
    }
};
void pose(Game& g,int id){
    g.run().flags=(id>=23?uint32_t(Tools):id>=16?uint32_t(Lung):id>=7&&id<=12?uint32_t(Boot):0);
    if(id>=24)g.run().flags|=West|East;
    if(id>=34)g.run().flags|=Bells;
    if(id>=38)g.run().flags|=Fuses;
    if(id>=40)g.run().flags|=Post;
    if(id==44)g.run().flags|=Stamps;
    int x=id>=3&&id<=7?443:40;
    if(id==2)x=240;
    if(id==0)x=87;
    if(id==38)x=68;
    g.enter(id,x,Ground);g.setMode(Mode::Playing);
    g.roomTime=g.playTime=2.72f;g.travel=0;g.p.invul=0;g.banner=0;g.saveLight=0;
    g.hintTime=0;
    if(id==1||id==4||id==11||id==24||id==29||id==35){g.chime();g.ring.life=.43f;}
    if(id==44){g.attack.x=177;g.attack.y=162;}
    if(id==40||id==43||id==44){auto pair=g.currentPair();g.ring={float(pair->ax),float(pair->ay)-10,0,0,3.8f,0};}
    if(id==19)g.attack={Event::Wave,0,1.5f,.97f,1.85f,-30.f,204.f,310.f,0};
    if(id==32)g.attack={Event::Rush,0,.3f,.97f,1.68f,-55,202.f,410.f,0};
}
void gallery(Renderer& r,Game& g,const fs::path& root,int zoom){
    PNG writer;fs::create_directories(root);
    auto save=[&](const wchar_t* file){
        r.draw(g);if(!writer.write(root/file,r.image,zoom))throw std::runtime_error("PNG encoding failed");
    };
    g.init({},261226,55);g.uiTime=1.18f;
    save(L"title.png");g.cursor=5;save(L"author-entry.png");
    g.setMode(Mode::About);save(L"author.png");g.cursor=1;save(L"author-web.png");
    g.start(0,0);g.travel=0;save(L"opening.png");
    for(int id=0;id<RoomCount;id++){
        pose(g,id);
        wchar_t file[64];std::swprintf(file,64,L"room-%02d.png",id);
        save(file);
    }
    g.run().relics=0x3bf;
    g.setMode(Mode::Map,39);save(L"map.png");
    g.setMode(Mode::Journal);save(L"journal.png");
    g.setMode(Mode::Pause);save(L"pause.png");
    g.previous=Mode::Pause;g.setMode(Mode::Options,2);save(L"options.png");
    g.setMode(Mode::Manual);save(L"manual.png");
    g.setMode(Mode::Phone);save(L"phone.png");
    g.setMode(Mode::Seed);save(L"seed.png");
    g.setMode(Mode::Continue);save(L"slots.png");
    for(int id=0;id<4;id++){
        g.finish(id);wchar_t file[64];std::swprintf(file,64,L"ending-%d.png",id);
        save(file);
    }
    g.setMode(Mode::Archive);save(L"archive.png");
    g.setMode(Mode::Credits);save(L"credits.png");
    g.setMode(Mode::Title);g.confirm(Question::Replace);save(L"confirm.png");
    std::wcout<<L"Rendered world and menus at "<<W*zoom<<L"x"<<H*zoom<<L" to "<<root<<L"\n";
}
void bench(Renderer& r,Game& g,int frames){
    g.init({},261226,221);g.start(0,0);
    unsigned guard=0;
    std::vector<double> timings;
    for(int id=-1;id<RoomCount;id++){
        if(id<0)g.setMode(Mode::Title);else pose(g,id);
        r.draw(g);
        for(int i=0;i<frames;i++){
            g.uiTime+=Step*2;g.playTime+=Step*2;g.roomTime+=Step*2;
            auto a=Clock::now();r.draw(g);auto b=Clock::now();
            guard+=r.image.pix[(i*541+174)%r.image.pix.size()];
            timings.push_back(std::chrono::duration<double,std::milli>(b-a).count());
        }
    }
    std::sort(timings.begin(),timings.end());
    double sum=0;for(double value:timings)sum+=value;
    auto q=[&](int pct){return timings[(timings.size()-1)*pct/100];};
    std::printf("Cached software renderer, %zu frames (no display, no sleeping): mean %.3f ms, p50 %.3f ms, p95 %.3f ms, p99 %.3f ms, max %.3f ms. Result %08x.\n",
        timings.size(),sum/timings.size(),q(50),q(95),q(99),q(100),guard);
}
void help(){
    std::puts("tide_check - native renderer verification tools\n"
        "  -h, --help          Show usage\n"
        "  --test              Check the renderer, keyboard, save and recovery\n"
        "  --window EXE        Exercise a hidden, isolated copy of the actual game\n"
        "  --audio             Verify waveOut playback with silent samples\n"
        "  --bench [N]         Benchmark N frames per scene (default 90, up to 1000)\n"
        "  --gallery DIR [Z]   Write PNG game captures to DIR with integer scaling Z (1 to 6)\n"
        "Examples: tide_check --test | tide_check --gallery .tmp/pics 2\n"
        "Exit 0 on success, 1 on failed test or export, 2 on invalid input.");
}
}
int main(int argc,char** argv){
    try {
        if(argc<2){help();return 0;}
        auto r=std::make_unique<Renderer>();auto g=std::make_unique<Game>();
        std::string cmd=argv[1];
        if(cmd=="--help"||cmd=="-h"){help();return 0;}
        if(cmd=="--gallery"&&(argc==3||argc==4)){
            int zoom=argc==4?std::atoi(argv[3]):1;
            if(zoom<1||zoom>6){help();return 2;}
            gallery(*r,*g,fs::path(argv[2]),zoom);
        }else if(cmd=="--bench"&&argc<=3){
            int frames=argc==3?std::atoi(argv[2]):90;
            if(frames<1||frames>1000){help();return 2;}
            bench(*r,*g,frames);
        }else if(cmd=="--test"&&argc==2){
            nativeFiles();
            bench(*r,*g,3);
            if(measure(L"沉铃")<=0)return 1;
        }else if(cmd=="--window"&&argc==3){
            windowSmoke(fs::path(argv[2]));
        }else if(cmd=="--audio"&&argc==2){
            audioSmoke();
        }else{help();return 2;}
    }catch(const std::exception& ex){std::fprintf(stderr,"%s\n",ex.what());return 1;}
    return 0;
}
