/* SPDX-License-Identifier: AGPL-3.0-or-later */
#pragma once
#include "home_dynamic_layout.h"
#include "home_folder_close_preview.h"

namespace home_layout {
// The deterministic app-to-folder destination bypasses the widget/mixin size
// getters. Scale its two canonical lengths before the original centering math.
inline bool folder_app_return_sites(const home_dynamic::Body& body,uint32_t va,
    uint32_t current,int32_t grid,int32_t value,const home_dynamic::Body& caller,
    uint32_t caller_va,std::array<uint32_t,2>& out) {
    using namespace home_dynamic;
    if(body.size()<16||body[0]!=0xa9bf79fdu||body[1]!=0xaa0f03fdu
      ||caller.size()<8||caller[0]!=0xa9bf79fdu||caller[1]!=0xaa0f03fdu)return false;
    unsigned callers=0;
    for(size_t i=1;i+3<caller.size();++i){uint32_t target_va=0;
        if(target(caller[i],caller_va+uint32_t(i*4),target_va)&&target_va==va){
            if(!ldx(caller[i-1],29,2)||!slot(imm9(caller[i-1]))
              ||caller[i+1]!=0xaa1d03efu||caller[i+2]!=0xa8c179fdu||caller[i+3]!=0xd65f03c0u)return false;
            ++callers;
        }
    }
    if(callers!=1||!field(grid)||!field(value))return false;
    std::array<uint32_t,2> sites{};unsigned count=0;int32_t scale_frame=0,width_frame=0;
    for(size_t i=0;i+8<body.size();++i){uint32_t to=0;
        if(!target(body[i],va+uint32_t(i*4),to)||to!=current
          ||!ldw(body[i+1],0,1)||imm9(body[i+1])!=grid||body[i+2]!=0x8b1c8021u
          ||!ldd(body[i+3],1,0)||imm9(body[i+3])!=value)continue;
        if(count>=2||!ldd(body[i+4],29,1)||!slot(imm9(body[i+4]))
          ||body[i+5]!=0x1e610802u)return false; // fmul d2,d0,d1: existing edit/fold scale
        if(count==0){
            scale_frame=imm9(body[i+4]);
            if(!std_(body[i+6],29,2)||!slot(imm9(body[i+6])))return false;
            width_frame=imm9(body[i+6]);
            if(width_frame==scale_frame)return false;
        }else{
            if(imm9(body[i+4])!=scale_frame||!ldd(body[i+6],29,0)
              ||imm9(body[i+6])!=width_frame)return false;
            // Extended frame store for height: MOVN x17,#imm; STR d2,[fp,x17].
            if((body[i+7]&0xffe0001fu)!=0x92800011u||body[i+8]!=0xfc316ba2u)return false;
            const int32_t height_frame=~int32_t((body[i+7]>>5)&65535);
            if(!slot(height_frame)||height_frame==width_frame||height_frame==scale_frame)return false;
        }
        // Height's MOVN x17 and indexed store must both remain inside the
        // replay: the backend uses x17 to jump back after the four words.
        sites[count]=uint32_t((i+(count?5:4))*4);++count;
    }
    if(count!=2||sites[1]<=sites[0]+16)return false;
    out=sites;return true;
}

struct FolderLanding {
    uint32_t site = 0;
    int item = 0, index = 0, cell_width = 0, cell_height = 0;
};

// Follow the selected item's index into the row/column Offset producer, then
// match that very Offset in the two centering expressions of the return Rect.
template<class Code>
inline FolderLanding folder_landing(const Code& code, const home_dynamic::Body& b,
        uint32_t va, const std::array<uint32_t,2>& scale) {
    using namespace home_dynamic;
    const size_t w = scale[0]/4, h = scale[1]/4;
    if (h+3 >= b.size() || w+4 >= h) return {};
    const int iw = imm9(b[w+2]), ih = ~int((b[h+2]>>5)&65535);
    if (!frame_slot(b,iw) || !frame_slot(b,ih)) return {};
    int item = 0, index = 0, origin = 0;
    for (size_t i=0; i+8<w; ++i) {
        uint32_t target_va;
        if (!ldx(b[i],29,0) || !ldw(b[i+1],0,1) || b[i+2]!=0x8b1c8021
            || b[i+3]!=0x93417c22 || b[i+4]!=0x36000041 || !ldx(b[i+5],1,2)
            || !ldx(b[i+6],29,1) || !target(b[i+7],va+uint32_t(4*(i+7)),target_va)
            || !stx(b[i+8],29,0)) continue;
        Body pos;
        if (!code.body(target_va,pos)) continue;
        // index % columns, cross stride * column, main stride * row + offset
        constexpr uint32_t mod[]={0x9ac10c03,0x9b018062};
        constexpr uint32_t col[]={0x1e612802,0x9e620000,0x1e600841};
        constexpr uint32_t row[]={0x9e620020,0x1e600883,0x1e632820};
        auto p=std::search(pos.begin(),pos.end(),std::begin(mod),std::end(mod));
        p=std::search(p,pos.end(),std::begin(col),std::end(col));
        if (std::search(p,pos.end(),std::begin(row),std::end(row))==pos.end()) continue;
        if (item) return {};
        item=imm9(b[i]); index=imm9(b[i+1]); origin=imm9(b[i+8]);
    }
    if (!frame_slot(b,item) || !field(index) || !frame_slot(b,origin)) return {};
    FolderLanding result;
    int rh=0;
    for (size_t i=h+4; i+14<b.size(); ++i) {
        // d6 = (cellHeight - iconHeight - titleHeight) / 2
        if (ldd(b[i-5],29,3) && (b[i-4]&0xffe0001f)==0x92800011
            && ~int((b[i-4]>>5)&65535)==ih && b[i-3]==0xfc716ba1
            && b[i]==0x1e613864 && b[i+1]==0x1e623885 && b[i+2]==0x1e601004 && b[i+3]==0x1e6418a6) {
            if (rh) return {};
            rh=imm9(b[i-5]);
        }
        // d8 = cell.x + folder.x, followed by horizontal centering and y + d6.
        if (!frame_slot(b,rh) || !ldx(b[i-5],29,0) || imm9(b[i-5])!=origin
            || !ldd(b[i-4],0,5) || !ldx(b[i-3],29,1) || !ldd(b[i-2],1,7)
            || b[i-1]!=0x1e6728a8 || !ldd(b[i],29,7) || !frame_slot(b,imm9(b[i]))
            || !ldd(b[i+1],29,5) || imm9(b[i+1])!=iw || b[i+2]!=0x1e6538e9
            || b[i+3]!=0x1e64192a || b[i+4]!=0x1e6a2909 || !ldd(b[i+7],0,8)
            || !ldd(b[i+11],1,8) || b[i+12]!=0x1e68296a || b[i+13]!=0x1e662948) continue;
        if (result.site || !preview_window(b,uint32_t(i*4))) return {};
        result={uint32_t(i*4),item,index,imm9(b[i]),rh};
    }
    return result;
}
}
