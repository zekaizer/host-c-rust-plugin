# Rust Plugins for Bare Metal C Host

## 핵심 기술

### 1. Dead Code Elimination 방지
```rust
#[no_mangle]
#[inline(never)]
pub extern "C" fn plugin_init() -> i32 { 0 }

// _start에서 함수 참조로 링커가 제거하지 못하게 함
#[no_mangle]
pub unsafe extern "C" fn _start() -> ! {
    let _ = plugin_init as *const ();
    let _ = plugin_execute as *const ();
    loop {}
}
```

### 2. 링커 스크립트 함수 보호
```ld
.text : {
    KEEP(*(.text.plugin_init))
    KEEP(*(.text.plugin_execute))
    KEEP(*(.text.plugin_shutdown))
} > PLUGIN
```

### 3. 크기 최적화 설정
```toml
[profile.release]
opt-level = "z"      # 크기 최적화
lto = true          # LTO 활성화
codegen-units = 1   # 단일 코드 유닛
panic = "abort"     # unwind 코드 제거
strip = false       # 디버깅용
```

### 4. ABI 호환성
```rust
#[no_mangle]
pub extern "C" fn plugin_execute(command: u32, arg1: i32, arg2: i32) -> i32 {
    match command {
        0 => 42,
        1 => 0x1337,
        _ => -1,
    }
}
```

### 5. 함수 오프셋 매핑 (C 호스트)
```c
// objdump로 확인한 하드코딩된 오프셋
uint8_t* code_base = base + metadata->header.code_offset;
if (strcmp(name, "plugin_init") == 0) {
    return code_base + 4;        // 오프셋 0x4
}
if (strcmp(name, "plugin_execute") == 0) {
    return code_base + 0xc;      // 오프셋 0xc
}
```

### 6. Semihosting 디버그 (C)
```c
static void semihosting_write0(const char* str) {
    register uint64_t x0 __asm__("x0") = 0x04;
    register uint64_t x1 __asm__("x1") = (uint64_t)str;
    __asm__ volatile("hlt 0xf000" : "+r"(x0) : "r"(x1) : "memory");
}
```

## 빌드 과정

### 자동 빌드 스크립트 (추천)
```bash
# 플러그인 선택하고 자동으로 빌드
./build_with_plugin.sh
```

### 수동 빌드
```bash
# 1. 빌드
cargo build --bin plugin_name --release --target aarch64-unknown-none

# 2. plugin-builder로 플러그인 생성
../tools/plugin-builder/target/release/plugin-builder \
  --input target/aarch64-unknown-none/release/plugin_name \
  --output plugin_final.bin \
  --exports plugin_init,plugin_execute,plugin_shutdown

# 3. C 헤더 생성
xxd -i plugin_final.bin > ../host/src/plugin_data.h
```

## 디버깅
```bash
# 함수 오프셋 확인
aarch64-none-elf-objdump -d target/.../plugin_name
```