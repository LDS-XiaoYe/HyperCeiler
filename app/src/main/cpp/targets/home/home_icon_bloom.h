// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "home_feature_code.h"

namespace home_layout::features {
struct IconBloom {
    uint32_t enabled = 0, update = 0;
    uint32_t thread_table = 0, ease_slot = 0, ease_field = 0;
};

// Match both icon wrappers, their common animation starter and the painter.
inline IconBloom icon_bloom(const Code& code) {
    using namespace home_dynamic;
    IconBloom result;
    uint32_t starter=0, set_state=0, zero=0, one=0;
    int32_t spring=0;
    unsigned matches=0;
    for (const auto& fn:code.functions()) {
        const auto& b=fn.words;
        uint32_t gate=0, reset=0, start=0, state=0;
        if (b.size()<18 || b[5]!=0x362000a0 || b[6]!=0xaa1603e0 || b[9]!=0xd65f03c0
            || b[10]!=0xf85f83a1 || b[12]!=b[10] || b[17]!=0xd65f03c0
            || !target(b[4],fn.va+16,gate) || !target(b[11],fn.va+44,reset)
            || !target(b[13],fn.va+52,start)) continue;
        Body g,r,t;
        if (!code.prefix(gate,31,g) || g[0]!=0xa9bf79fd || g[1]!=0xaa0f03fd
            || g[4]!=0x362002e0 || g[27]!=0x9100c2c0 || g[30]!=0xd65f03c0
            || !code.prefix(reset,28,r) || !code.prefix(start,35,t)
            || !ldw(r[10],0,1) || !ldw(t[3],1,0) || imm9(r[10])!=imm9(t[3])
            || !field(imm9(t[3])) || !target(r[23],reset+92,state)
            || r[27]!=0xd65f03c0
            || (r[14]&0xffc003ff)!=0xf9400362 || (t[28]&0xffc003ff)!=0xf9400362
            || r[15]!=t[29] || t[34]!=0xd65f03c0) continue;
        if (matches && (gate!=result.enabled || starter!=start || spring!=imm9(t[3])
            || set_state!=state || zero!=r[14] || one!=t[28])) return {};
        result.enabled=gate; spring=imm9(t[3]);
        starter=start; set_state=state; zero=r[14]; one=t[28]; ++matches;
    }
    if (matches!=2) return {};
    // Confirm that the gate also feeds the painter's stroke config, not
    // just an animation switch.
    unsigned painters=0;
    for (const auto& fn:code.functions()) {
        const auto& b=fn.words;
        uint32_t callee=0;
        if (b.size()>=16 && b[5]==0x6b16003f && b[10]==0xd65f03c0
            && target(b[11],fn.va+44,callee) && callee==result.enabled
            && stx(b[12],29,0) && ldx(b[14],29,1) && imm9(b[12])==imm9(b[14])
            && mem(b[15],0xb8000000,0,1)) ++painters;
    }
    if (painters!=1) return {};

    // The starter reads the dedicated ease from the isolate static table,
    // stores it on Value and calls Value.to. Verify the same field there.
    Body t,to,internal;
    uint32_t animate=0,begin=0;
    if (!code.prefix(starter,35,t) || (t[12]&0xffc003ff)!=0xf9400340
        || (t[13]&0xffc003ff)!=0xf9400000 || t[20]!=0xf85f83a1
        || !mem(t[21],0xb8000000,1,0) || !field(imm9(t[21]))
        || !target(t[30],starter+120,animate) || !code.prefix(animate,326,to)
        || !ldw(to[141],1,0) || imm9(to[141])!=imm9(t[21])
        || !target(to[324],animate+324*4,begin) || !code.prefix(begin,14,internal)
        || internal[3]!=0x9100c2c0 || !mem(internal[12],0xb8000000,2,0)
        || !ldw(internal[13],2,0)) return result;

    // Link the running flag and target fields written/read by _toInternal
    // to the ticker. Only accept elapsed time feeding the simulation step.
    for (const auto& fn:code.functions()) {
        const auto& b=fn.words;
        if (b.size()<130 || b[4]!=0xf81f03a1 || !ldw(b[6],3,0)
            || imm9(b[6])!=imm9(internal[12]) || !ldw(b[9],3,4)
            || imm9(b[9])!=imm9(internal[13]) || !ldw(b[14],3,1)) continue;
        for (size_t i=16;i+9<b.size();++i) {
            if (b[i]!=0x1e611802 || b[i-2]!=0xfc407000 || (b[i-1]&0xffc003ff)!=0xfd400361
                || b[i+1]!=0xf85f03a2 || !ldw(b[i+2],2,1) || imm9(b[i+2])!=imm9(b[14])
                || b[i+3]!=0x8b1c8021 || b[i+4]!=0xf85ff020 || b[i+6]!=0x4ea21c40
                || b[i+9]!=0xd63f03c0) continue;
            if (result.update) return {};
            result.update=fn.va+i*4;
        }
    }
    result.thread_table=((t[12]>>10)&4095)*8;
    result.ease_slot=((t[13]>>10)&4095)*8;
    result.ease_field=imm9(t[21]);
    return result;
}
}
