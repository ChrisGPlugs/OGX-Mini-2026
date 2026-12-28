#!/usr/bin/env bash
set -euo pipefail
base="$(cd "$(dirname "$0")/.." && pwd)"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/hardware" "$tmp/pico"
cat > "$tmp/hardware/flash.h" <<'MOCK_EOF'
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cassert>
#define FLASH_PAGE_SIZE 256u
#define FLASH_SECTOR_SIZE 4096u
#define PICO_FLASH_SIZE_BYTES (2u*1024u*1024u)
extern unsigned char mock_flash[PICO_FLASH_SIZE_BYTES];
#define XIP_BASE (reinterpret_cast<uintptr_t>(mock_flash))
inline void flash_range_erase(uint32_t addr, size_t size) { assert(addr>=PICO_FLASH_SIZE_BYTES-49152 && addr+size<=PICO_FLASH_SIZE_BYTES-16384); memset(mock_flash+addr,255,size); }
extern bool fail_header;
inline void flash_range_program(uint32_t addr,const uint8_t* p,size_t size) { assert(addr>=PICO_FLASH_SIZE_BYTES-49152 && addr+size<=PICO_FLASH_SIZE_BYTES-16384); if(fail_header && (addr%16384)==0) return; for(size_t i=0;i<size;i++){assert((mock_flash[addr+i]&p[i])==p[i]);mock_flash[addr+i]&=p[i];} }
MOCK_EOF
cat > "$tmp/hardware/sync.h" <<'MOCK_EOF'
#pragma once
inline unsigned save_and_disable_interrupts(){return 0;}
inline void restore_interrupts(unsigned){}
MOCK_EOF
cat > "$tmp/pico/flash.h" <<'MOCK_EOF'
#pragma once
#define PICO_OK 0
inline int flash_safe_execute(void(*f)(void*),void* p,unsigned){f(p);return 0;}
MOCK_EOF
cat > "$tmp/pico/mutex.h" <<'MOCK_EOF'
#pragma once
struct mutex_t {};
inline void mutex_init(mutex_t*){}
inline void mutex_enter_blocking(mutex_t*){}
inline void mutex_exit(mutex_t*){}
MOCK_EOF
cat > "$tmp/test.cpp" <<'MOCK_EOF'
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <cassert>
#include <hardware/flash.h>
unsigned char mock_flash[PICO_FLASH_SIZE_BYTES];
asm(".globl __flash_binary_end\n.set __flash_binary_end, mock_flash");
bool fail_header=false;
#define OGXM_SETTINGS_FORK_ID "test"
#define OGXM_SETTINGS_REPO_ID "repo"
#define OGXM_SETTINGS_BUILD_ID "sha"
#define FIRMWARE_VERSION "v1"
#define private public
#include "NVSTool.h"
#undef private
int main(){
 memset(mock_flash,255,sizeof(mock_flash));
 memset(mock_flash+sizeof(mock_flash)-16384,0x5a,16384);
 NVSTool n; assert(n.writable()); unsigned char x=42,y=0;
 assert(n.write("test",&x,1)); assert(n.read("test",&y,1)&&y==42);
 assert(!n.read("test",&y,2));
 unsigned char blob[240]{};blob[239]=1;assert(n.write("diag",blob,240));
 NVSTool boot;assert(boot.read("test",&y,1)&&y==42);
 fail_header=true;x=43;assert(!boot.write("test",&x,1));fail_header=false;
 NVSTool recovery;assert(recovery.read("test",&y,1)&&y==42);
 assert(recovery.write("test",&x,1));NVSTool after;assert(after.read("test",&y,1)&&y==43);
 assert(after.erase_all());NVSTool blank;assert(!blank.read("test",&y,1));
 for(unsigned i=sizeof(mock_flash)-16384;i<sizeof(mock_flash);i++)assert(mock_flash[i]==0x5a);
 puts("mock flash commit and recovery passed");
}
MOCK_EOF
g++ -std=c++17 -Wall -Wextra -Werror -I"$tmp" -I"$base/src/UserSettings" "$tmp/test.cpp" -o "$tmp/test"
"$tmp/test"
