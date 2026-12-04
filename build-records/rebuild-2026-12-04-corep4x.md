# Rebuild Core P4X firmware fixtures

The Arduino sketches are from the English M5Stack documentation. The exact
code fences, documentation revisions and source hashes are in the manifests.
The display and touch sketches were copied from the rendered code blocks,
which omit the final newline present in the Markdown source.

Use macOS arm64 Arduino CLI 1.6.0, M5Stack board package 3.3.10-a, M5Unified
0.3.1 and M5GFX 0.3.1. PSRAM and hardware USB CDC are enabled. The Info debug
level exposes the unmodified M5GFX detector's board ID on the guest console.

```sh
export ARDUINO_DIRECTORIES_USER="$PWD/user"
index=https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
arduino-cli core update-index --additional-urls "$index"
arduino-cli core install m5stack:esp32@3.3.10-a --additional-urls "$index"
arduino-cli lib install M5Unified@0.3.1 M5GFX@0.3.1
```

Use a work directory containing `build/<case>/sketch/sketch.ino` and a
library directory at `user/libraries`. Set `ARDUINO_DIRECTORIES_USER` to
that `user` directory. From the work directory:

```sh
export TZ=UTC SOURCE_DATE_EPOCH=1795651200
export ARDUINO_DIRECTORIES_USER="$PWD/user"
fqbn=m5stack:esp32:m5stack_corep4x:PSRAM=enabled,USBMode=hwcdc,CDCOnBoot=cdc,DebugLevel=info
work_phys=$(pwd -P)
work_logical=$(pwd -L)
arduino_data=${ARDUINO_DIRECTORIES_DATA:-"$HOME/Library/Arduino15"}
flags=
for kind in file debug macro; do
  flags="$flags \"-f${kind}-prefix-map=$work_phys=/build-env/corep4x\""
  flags="$flags \"-f${kind}-prefix-map=$work_logical=/build-env/corep4x\""
  flags="$flags \"-f${kind}-prefix-map=$arduino_data=/build-env/arduino-data\""
done
case_name=display
arduino-cli compile --fqbn "$fqbn" -j 1 --build-path "$PWD/build/$case_name/out" \
  --build-property "compiler.c.extra_flags=$flags" \
  --build-property "compiler.cpp.extra_flags=$flags" \
  --build-property "compiler.S.extra_flags=$flags" "$PWD/build/$case_name/sketch"
```

The archives contain the compiler-emitted merged images and their segments.
The flash map uses bootloader at 0x2000, partition table at 0x8000, shared
boot_app0 at 0xe000, and application at 0x10000. Build metadata and replay
outcomes are bound to the bytes in each manifest.

For RTC, battery and IMU, run `riscv32-esp-elf-objcopy --strip-debug` on a copy of
the ELF before archiving it. The debug section contains a compiler working
directory. Defined symbols matched before and after stripping. The BIN
files are the original compiler-emitted bytes and were the replay inputs.

## UserDemo

Check out [M5CoreP4X-UserDemo at 2bd4c4435ccb2d9deebe5783bf3b4fb3aed80923](https://github.com/m5stack/M5CoreP4X-UserDemo/tree/2bd4c4435ccb2d9deebe5783bf3b4fb3aed80923)
and initialize its Git submodules at the recorded revisions. Use ESP-IDF
v6.1 at `fff9895c82d744c7237be8847347bdd1b07c6643` with its RISC-V GCC
15.2.0 toolchain. The upstream dependency lock was used as checked in.
The archived copies of the lock, defaults and partition table identify
the inputs. The rest of the source is available at the pinned revision.

```sh
. "$IDF_PATH/export.sh"
IDF_TARGET=esp32p4 idf.py build
cd build
python -m esptool --chip esp32p4 merge-bin --pad-to-size 16MB -o user-demo.merged.bin \
  0x2000 bootloader/bootloader.bin 0x9000 partition_table/partition-table.bin \
  0x20000 m5corep4x_user_demo.bin 0xc20000 storage.bin
```

The UserDemo artifact is a source build that includes its generated SPIFFS
partition. The manifest records the tested bytes. Build dates can change
the binary hash. The test uses virtual-device validation with the P4 ECO5
ROM and the Core P4X board on the native esp32sim CLI.
