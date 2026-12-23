#pragma once
// The one incremental BSP metadata parse for the current map, shared by route
// goals, minimap items and the supply radar. Included inside namespace supplyradar;
// radarMap is the map identity, ResetDisplay drops radar rows built from the
// previous data, and ClearMap ends this data's lifetime.
static map_supply::Map supplyHints;static Blob supplyBytes;static void* supplyFile;static unsigned supplyRead;
static int metadataMode=-1;
static map_supply::Parser supplyParser;
static unsigned entityBytes,modelOffset,modelBytes;
static void CloseSupplyMap(){supplyParser.Cancel();if(supplyFile&&filesystem)VCall<void(__thiscall*)(void*,void*)>(filesystem,3)(filesystem,supplyFile);supplyFile=nullptr;supplyBytes.Clear();supplyRead=0;supplyHints.Clear();}
static void OpenSupplyMap(const char* path){
    
    if(!filesystem||!MethodOK(filesystem,4)||!MethodOK(filesystem,5))return;
    auto file=VCall<void*(__thiscall*)(void*,const char*,const char*,const char*)>(filesystem,2)(filesystem,path,"rb","GAME");if(!file)return;
    unsigned bytes=VCall<unsigned(__thiscall*)(void*,void*)>(filesystem,7)(filesystem,file);unsigned char header[1036]{};
    int got=VCall<int(__thiscall*)(void*,void*,int,void*)>(filesystem,0)(filesystem,header,sizeof header,file);
    bool valid=bytes>=sizeof header&&got==sizeof header&&*(unsigned*)header==0x50534256u&&(*(unsigned*)(header+4)==20||*(unsigned*)(header+4)==21);
    int offset=*(int*)(header+8),length=*(int*)(header+12);const bool reordered=offset<int(sizeof header);if(reordered){offset=*(int*)(header+12);length=*(int*)(header+16);}
    valid=valid&&offset>=int(sizeof header)&&length>0&&unsigned(length)<=map_supply::MaxBytes&&unsigned(offset)<=bytes&&unsigned(length)<=bytes-unsigned(offset)&&!*(unsigned*)(header+20);
    // LUMP_MODELS (14). Read only for route consumers, using the same
    // bounded file slices as the entity lump. Compressed models are optional.
    entityBytes=unsigned(length);modelBytes=0;
    if(valid&&(metadataMode&4)){
        const unsigned char* lump=header+8+14*16;
        unsigned start=*(const unsigned*)(lump+(reordered?4:0));
        unsigned size=*(const unsigned*)(lump+(reordered?8:4));
        if(start>=sizeof header&&start<=bytes&&size<=bytes-start&&size<=4096*48&&!(size%48)&&!*(const unsigned*)(lump+12)){
            modelOffset=start;modelBytes=size;
        }
    }
    if(valid&&supplyBytes.Allocate(entityBytes+modelBytes)){VCall<void(__thiscall*)(void*,void*,int,int)>(filesystem,4)(filesystem,file,offset,0);valid=VCall<unsigned(__thiscall*)(void*,void*)>(filesystem,5)(filesystem,file)==unsigned(offset);if(valid){supplyFile=file;supplyRead=0;return;}}
    VCall<void(__thiscall*)(void*,void*)>(filesystem,3)(filesystem,file);supplyBytes.Clear();
}
static void SyncMetadata(bool minimapItems,bool radarItems,bool routeGoals){
    const int mode=(minimapItems||(radarItems&&options::values[options::MapMetadata])?1:0)|(radarItems&&options::EnabledId(34)?2:0)|(routeGoals?4:0);if(metadataMode==mode)return;
    // Supplies (1) and brush models (4) are the only extra data a parse can add.
    // A narrower request keeps what is loaded so remaining consumers never lose it.
    if(metadataMode>0&&mode&&!(mode&~metadataMode&5)){ResetDisplay();return;}
    metadataMode=mode;
    CloseSupplyMap();ResetDisplay();
    if(!mode||!radarMap[0])return;char path[256];unsigned n=TextLength(radarMap),at=0;
    if(!(n>5&&radarMap[0]=='m'&&radarMap[1]=='a'&&radarMap[2]=='p'&&radarMap[3]=='s'&&radarMap[4]=='/')){CopyText(path,sizeof path,"maps/");at=5;}
    unsigned length=n;if(n>=4&&Same(radarMap+n-4,".bsp"))length-=4;if(at+length+5>=sizeof path)return;
    for(unsigned i=0;i<length;++i)path[at++]=radarMap[i];CopyText(path+at,sizeof(path)-at,".bsp");OpenSupplyMap(path);
}
static void ReadSupplyMap(){
    if(!supplyFile&&!supplyParser.Active())return;
    
    if(supplyFile){
        if(supplyRead==entityBytes){
            VCall<void(__thiscall*)(void*,void*,int,int)>(filesystem,4)(filesystem,supplyFile,int(modelOffset),0);
            if(VCall<unsigned(__thiscall*)(void*,void*)>(filesystem,5)(filesystem,supplyFile)!=modelOffset)modelBytes=0;
        }
        unsigned size=(supplyRead<entityBytes?entityBytes:entityBytes+modelBytes)-supplyRead;if(size>64*1024)size=64*1024;
        if(size){
            int got=VCall<int(__thiscall*)(void*,void*,int,void*)>(filesystem,0)(filesystem,supplyBytes.data+supplyRead,int(size),supplyFile);
            if(got<=0||unsigned(got)>size){
                if(supplyRead<entityBytes){CloseSupplyMap();return;}
                modelBytes=0;
            }else supplyRead+=unsigned(got);
            if(supplyRead<entityBytes+modelBytes)return;
        }
        VCall<void(__thiscall*)(void*,void*)>(filesystem,3)(filesystem,supplyFile);supplyFile=nullptr;
        if(!supplyParser.Begin(supplyHints,supplyBytes.data,entityBytes,(metadataMode&1)!=0,supplyBytes.data+entityBytes,modelBytes)){CloseSupplyMap();return;}
    }
    if(!supplyParser.Step())return;
    bool parsed=supplyHints.loaded;if(parsed){supplyHints.checkpoint.Resolve(radarMap);}supplyParser.Cancel();supplyBytes.Clear();
    
    ResetDisplay();
}
