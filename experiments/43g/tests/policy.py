"""Compile the actual selection, registry filtering and open code in a mock IOKit."""
import sys,pathlib
folder=pathlib.Path('kernel/patches/oneios-hosted/gpu')
a=(folder/'OneiOSAdreno.cpp').read_text()
w=(folder/'OneiOSGpu.cpp').read_text()
staged=(pathlib.Path('tools/oneios-tool/crates/oneios-kernel/src/staged/gpu.rs'))
staged=staged.read_text()
assert 'oneios_gpu_discovery_hidden_here()' in staged
assert staged.count('oneios_gpu_discovery_hidden(key')==4
assert staged.count('oneios_gpu_open_refused(type)')==1
assert 'oneios_gpu_accelerator_properties(accelerator)' in staged
assert 'oneios_gpu3d_fd512 = oneios_gpu_is_fd512(answer + sizeof(Header), bytes);' in w
assert 'volatile uint32_t oneios_gpu3d_fd512;' in w
assert 'gFdCa20 ? " and backboardd" : " only"' in a
cut=a[a.index('namespace {\nbool gFdCa20'):a.index('bool oneios_adreno_parent_bound(void)\n{')]
src=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <map>
#include <array>
#include "OneiOSGpuChoice.h"
using UInt32=uint32_t;
using SInt32=int32_t;
constexpr uint32_t DROIDVM_VIRTGPU_OPEN_TYPE=0x4149;
extern "C" {
volatile uint32_t oneios_gpu3d_state=3, oneios_gpu3d_context_type=1,oneios_gpu3d_fd512=0;
int proc_selfpid() {return 100;}
static const char *process="backboardd";
void proc_selfname(char *out, int len) {std::snprintf(out, size_t(len), "%s", process);}
}
static int OSIncrementAtomic(volatile SInt32 *ptr){return (*ptr)++;}
static bool OSCompareAndSwap(UInt32 old, UInt32 next, volatile UInt32 *ptr){
    if (*ptr!=old) return false;
    *ptr=next;
    return true;
}
static std::string lastLog;
template <typename... Args>
static void IOLog(const char *format, Args... a){
    char msg[256]={};
    std::snprintf(msg,sizeof msg,format,a...);
    lastLog=msg;
}
static size_t strlcpy(char *to, const char *from, size_t n) {
    std::snprintf(to,n,"%s",from);
    return std::strlen(from);
}
static std::map<std::string,uint32_t> args;
static unsigned caReads;
static bool PE_parse_boot_argn(const char *name, void *value, int n) {
    if(!std::strcmp(name,"oneios-key2-ca20")) ++caReads;
    auto found=args.find(name);
    if(found==args.end())return false;
    assert(n==4);
    std::memcpy(value,&found->second,4);
    return true;
}
struct IOService {
    std::map<std::string,std::string> properties;
    void setProperty(const char *k,const char *v) {properties[k]=v;}
    void removeProperty(const char *k){properties.erase(k);}
};
''' +cut+ r'''
int main(){
    unsigned branches=0;
    for(unsigned state=0;state<5;++state)for(unsigned context=0;context<4;++context)
    for(int metal:{-1,0,1})for(int amd:{-1,0,1})for(int hid:{0,1})for(int fd:{0,1}){
        unsigned why,orig;
        auto chosen=oneios_gpu_probe_choice(state,context,metal,amd,0,hid,fd,&why);
        auto before=oneios_gpu_accelerator_choice(state,context,metal,amd,&orig);
        assert(chosen==before && why==orig);
        assert(oneios_gpu_probe_choice(state,context,metal,amd,2,hid,fd,nullptr)==ONEIOS_ACCEL_NONE);
        bool ready=state==3 && context==1 && metal==0 && amd!=1 && hid==1 && fd==1;
        auto requested=oneios_gpu_probe_choice(state,context,metal,amd,1,hid,fd,&why);
        assert(requested==(ready?ONEIOS_ACCEL_FD512_PROBE:ONEIOS_ACCEL_NONE));
        ++branches;
    }
    printf("PASS: %u combinations, defaults, opt-in, invalid marker\n",branches);

    std::array<unsigned char,161> buf{};
    auto *b=buf.data()+1;
    b[0]=2; b[16]=1; b[49]=2; b[65]=2; b[66]=1; b[67]=5;
    assert(oneios_gpu_is_fd512(b,160));
    assert(!oneios_gpu_is_fd512(nullptr,160));
    for(unsigned n=0;n<160;++n) assert(!oneios_gpu_is_fd512(b,n));
    for(int off:{0,16,48,64,68})for(int i=0;i<4;++i){
        b[off+i]^=1;
        assert(!oneios_gpu_is_fd512(b,160));
        b[off+i]^=1;
    }
    printf("PASS: wire v2 MSM FD512 capset, 160 truncations, null and 20 identity mutations\n");

    unsigned boots=0;
    for(unsigned state:{2u,3u})for(unsigned context:{0u,1u,2u})
    for(int metal:{-1,0,1})for(int amd:{-1,0,1})for(int hid:{-1,0,1,2})for(int fd:{0,1})
    for(int mark:{-1,0,1,2})for(int ca:{-1,0,1,2,255}){
        args.clear();
        if (metal>=0) args["oneios-gpu-metal"]=metal;
        if (amd>=0) args["oneios-gpu-amd"]=amd;
        if (hid>=0) args["oneios-hid16"]=hid;
        if (mark>=0) args["oneios-key2-fd20"]=mark;
        if (ca>=0) args["oneios-key2-ca20"]=ca;
        oneios_gpu3d_state=state;
        oneios_gpu3d_context_type=context;
        oneios_gpu3d_fd512=fd;
        oneios_gpu_accelerator_decided=0;
        caReads=0;
        const bool ready=mark==1 && state==3 && context==1 && metal==0 && amd!=1 && hid==1 && fd==1;
        const auto original=oneios_gpu_accelerator_choice(state,context,metal,amd,nullptr);
        const auto expected=mark>0 ? unsigned(ready?ONEIOS_ACCEL_FD512_PROBE:ONEIOS_ACCEL_NONE) : original;
        assert(oneios_adreno_wanted()==(expected!=ONEIOS_ACCEL_NONE));
        assert(oneios_gpu_accelerator==expected);
        assert(fdProbe()==ready && gFdCa20==(ready && ca==1));
        assert(caReads==unsigned(ready));
        if (ready) {
            process="backboardd";
            assert(oneios_gpu_discovery_hidden("IOGLESBundleName")==(ca!=1));
            assert(oneios_gpu_open_refused(0x4149)==(ca!=1));
            assert(oneios_gpu_discovery_hidden("MetalPluginName"));
            assert(oneios_gpu_open_refused(1));
        }
        ++boots;
    }
    printf("PASS: %u mocked boots, CA marker read only on valid FD512 probe, no independent accelerator\n",boots);
    oneios_gpu3d_state=3;
    oneios_gpu3d_context_type=1;
    oneios_gpu3d_fd512=0;
    oneios_gpu_accelerator_decided=0;
    args={{"oneios-key2-fd20",1},{"oneios-hid16",1},{"oneios-gpu-metal",0}};
    assert(!oneios_adreno_wanted()); // capset missing
    oneios_gpu3d_fd512=1;
    assert(!oneios_adreno_wanted()); // choice fixed after the start
    oneios_gpu_accelerator_decided=0; // next mocked boot
    assert(oneios_adreno_wanted() && fdProbe() && !radeon());
    IOService obj;
    obj.setProperty("MetalPluginName",oneios_gpu_metal_plugin());
    obj.setProperty("MetalPluginClassName",oneios_gpu_metal_class());
    oneios_gpu_accelerator_properties(&obj);
    obj.setProperty("IOGLESBundleName",oneios_gpu_gles_bundle());
    assert(!obj.properties.count("MetalPluginName") && !obj.properties.count("MetalPluginClassName"));
    assert(obj.properties.at("IOGLESBundleName")=="OneiOSFreedrenoGL");
    assert(obj.properties.at("OneiOSDrmContext")=="msm");
    assert(!oneios_gpu_is_fd_probe(nullptr));
    for(const char *who : {"key2-fd-probe", "backboardd", "SpringBoard", "", "key2-fd-pro", "key2-fd-probe2", "KEY2-FD-PROBE"}){
        process=who;
        bool probe=std::strcmp(process,"key2-fd-probe")==0;
        assert(oneios_gpu_discovery_hidden_here());
        assert(oneios_gpu_discovery_hidden("IOGLESBundleName")==!probe);
        assert(!oneios_gpu_discovery_hidden("OneiOSDrmContext"));
        assert(!oneios_gpu_discovery_hidden(nullptr));
        for(const char *key:{"MetalPluginName","MetalPluginClassName","IOGLESMetalBundleName","IOGLESDefaultUseMetal"})
            assert(oneios_gpu_discovery_hidden(key));
        for(unsigned type:{0u,1u,0x4147u,0x4148u,0x41470001u,0x4149u,0x414au,0xffffffffu})
            assert(oneios_gpu_open_refused(type)==!(probe && type==0x4149u));
    }
    printf("PASS: probe only, seven process names, four hidden Metal keys, open type 0x4149, property callback and staged hook anchors\n");
    process="backboardd";
    args["oneios-key2-ca20"]=1;
    assert(oneios_adreno_wanted() && oneios_gpu_discovery_hidden("IOGLESBundleName")); // no runtime switch
    oneios_gpu_accelerator_decided=0;
    assert(oneios_adreno_wanted() && fdProbe() && gFdCa20);
    args.clear();
    assert(oneios_adreno_wanted() && !oneios_gpu_discovery_hidden("IOGLESBundleName"));
    IOService ui;
    ui.setProperty("MetalPluginName",oneios_gpu_metal_plugin());
    ui.setProperty("MetalPluginClassName",oneios_gpu_metal_class());
    oneios_gpu_accelerator_properties(&ui);
    ui.setProperty("IOGLESBundleName",oneios_gpu_gles_bundle());
    assert(!ui.properties.count("MetalPluginName") && !ui.properties.count("MetalPluginClassName"));
    assert(ui.properties.at("IOGLESBundleName")=="OneiOSFreedrenoGL");
    assert(ui.properties.at("OneiOSDrmContext")=="msm");
    for (const char *who:{"key2-fd-probe","backboardd","SpringBoard","backboard","backboardd0","Backboardd",
                         "backboardd ","backboardd.helper","com.apple.backboardd","", "KEY2-FD-PROBE",
                         "key2-fd-probe2","xbackboardd","backboardd12345678901234567890123456789"}) {
        process=who;
        const bool allowed=!std::strcmp(process,"key2-fd-probe") || !std::strcmp(process,"backboardd");
        assert(oneios_gpu_discovery_hidden_here());
        assert(oneios_gpu_discovery_hidden("IOGLESBundleName")==!allowed);
        assert(!oneios_gpu_discovery_hidden("OneiOSDrmContext"));
        for(const char *key:{"MetalPluginName","MetalPluginClassName","IOGLESMetalBundleName","IOGLESDefaultUseMetal"})
            assert(oneios_gpu_discovery_hidden(key));
        for(unsigned type:{0u,1u,0x4147u,0x4148u,0x41470001u,0x4149u,0x414au,0xffffffffu})
            assert(oneios_gpu_open_refused(type)==!(allowed && type==0x4149u));
        lastLog.clear();
        oneios_gpu_context_made(17,6);
        assert(lastLog==(allowed ? std::string("oneios-fd512: ")+who+" context 17 capset 6 (creation only)\n" : ""));
    }
    printf("PASS: opted-in GLES only, exact client names, registry, type filter, context labels, cached boot decision\n");
    for (const char *who:{"key2-fd-probe","backboardd"}) {
        process=who;
        for(unsigned i=1; i<=8; ++i){
            lastLog.clear();
            oneios_gpu_context_made(18,6);
            assert(lastLog.empty()==(i==8));
        }
    }
    printf("PASS: independent log limits of eight contexts per client\n");
    args.clear();
    oneios_gpu_accelerator_decided=0;
    assert(oneios_adreno_wanted() && !fdProbe() && !radeon());
    assert(!oneios_gpu_discovery_hidden_here());
    assert(!oneios_gpu_discovery_hidden("MetalPluginName"));
    assert(std::strcmp(oneios_gpu_gles_bundle(),"AppleMetalGLRenderer")==0);
    oneios_gpu3d_context_type=2;
    oneios_gpu_accelerator_decided=0;
    args={{"oneios-gpu-amd",1},{"oneios-gpu-amd-gl",1}};
    process="backboardd";
    assert(oneios_adreno_wanted() && !fdProbe() && radeon());
    assert(oneios_gpu_discovery_hidden_here());
    assert(!oneios_gpu_discovery_hidden("IOGLESBundleName"));
    assert(oneios_gpu_discovery_hidden("MetalPluginName"));
    assert(std::strcmp(oneios_gpu_gles_bundle(),"OneiOSRadeonGL")==0);
    printf("PASS: unchanged default Adreno policy, unchanged A56 Radeon GL + CPU policy\n");
}
'''
pathlib.Path(sys.argv[1]).write_text(src)
