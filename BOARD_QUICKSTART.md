# AX650/M4N 板端编译与运行

本文只讲**在板子上原生编译**（不需要 x86 交叉编译）。仓库里的
`deploy/build_on_board.sh` 和 `deploy/run_on_board.sh` 已经把路径和
`LD_LIBRARY_PATH` 处理好。

目标板：Sipeed M4N / AX650N，Ubuntu 22.04 arm64。

---

## 0. 把仓库放到板子上

从 U 盘拷贝（U 盘挂载点以实际为准）：

```bash
cp -r /media/ax650/Sc_vision_ax650 ~/Sc_vision_ax650
cd ~/Sc_vision_ax650
```

或者用 scp：

```bash
scp -r Sc_vision_ax650 root@<板子IP>:~/
```

仓库里已经包含：

```text
assets/rp24_0526.axmodel      # 装甲板模型（AX650）
configs/ax650.yaml            # AX650 配置，backend: axengine
deploy/build_on_board.sh      # 板端编译脚本
deploy/run_on_board.sh        # 板端运行脚本
```

---

## 1. 安装编译依赖

```bash
cd ~/Sc_vision_ax650
sudo bash deploy/install_board_deps.sh
```

它会安装 OpenCV、Eigen、fmt、spdlog、yaml-cpp、nlohmann-json、Ceres、
libusb 等。

如果 apt 卡在 `wifi6-adapter-linux-driver` 的 postinst（没有内核头文件）：

```bash
sudo dpkg --remove --force-remove-reinstreq wifi6-adapter-linux-driver
sudo dpkg --configure -a
sudo apt --fix-broken install
sudo bash deploy/install_board_deps.sh
```

确认 OpenCV 的 CMake 配置存在：

```bash
find /usr -name OpenCVConfig.cmake 2>/dev/null
# 正常应看到 /usr/lib/aarch64-linux-gnu/cmake/opencv4/OpenCVConfig.cmake
```

---

## 2. 准备 AX Engine 头文件和库

先看板子里有没有运行库：

```bash
ls -l /soc/lib/libax_engine.so* /soc/lib/libax_sys.so*
```

有库、缺头文件时：

```bash
sudo bash deploy/install_ax_headers.sh
ls -l /soc/include/ax_engine_api.h
```

如果运行库不在 `/soc/lib`：

```bash
find / -name 'libax_engine.so*' 2>/dev/null
find / -name 'libax_sys.so*' 2>/dev/null
```

记下实际路径，编译时显式指定（见第 3 节备选命令）。

---

## 3. 编译

默认编译**上车主程序 + 视频测试**：

```bash
cd ~/Sc_vision_ax650
bash deploy/build_on_board.sh
```

只编上车主程序：

```bash
bash deploy/build_on_board.sh --formal
```

生成：

```text
build_ax650/standard_mpc_se        # 正式自瞄（上车）
build_ax650/detector_video_test    # 离线视频识别测试
```

底层命令等价于：

```bash
cmake -S . -B build_ax650 \
  -DCMAKE_BUILD_TYPE=Release \
  -DUSE_OPENVINO=OFF \
  -DUSE_AX_ENGINE=ON \
  -DAX_RUNTIME_ROOT=/soc \
  -DBUILD_TESTS=ON

cmake --build build_ax650 --parallel 8 --target standard_mpc_se detector_video_test
```

`--parallel 8` 对应 AX650N 的 8 个 Cortex-A55 核；不要用 `-j` 不写数字，
否则可能开太多进程把内存打满。编译时可以用 `top` / `htop` 看 `cc1plus`
是否在跑，`cmake --build` 没输出但 CPU 有占用就是正常在编。

如果 AX 库不在 `/soc`，把上面的 `-DAX_RUNTIME_ROOT=/soc` 换成：

```bash
-DAX_INCLUDE_DIR=/path/to/include \
-DAX_ENGINE_LIBRARY=/path/to/libax_engine.so \
-DAX_SYS_LIBRARY=/path/to/libax_sys.so
```

---

## 4. 运行正式自瞄（上车）

先给串口权限（只需一次，之后重新登录）：

```bash
sudo usermod -aG dialout $USER
```

运行：

```bash
cd ~/Sc_vision_ax650
bash deploy/run_on_board.sh standard_mpc_se configs/ax650.yaml
```

`run_on_board.sh` 会自动：

```bash
export LD_LIBRARY_PATH=/soc/lib:$PWD/io/mindvision/lib/arm64:$PWD/io/hikrobot/lib/arm64:$LD_LIBRARY_PATH
cd ~/Sc_vision_ax650
```

`configs/ax650.yaml` 里的关键项：

```yaml
yolo_name: rp24
rp24_model_path: assets/rp24_0526.axmodel
backend: axengine
npu_mode: 3
camera_name: "mindvision"
can_interface: "can0"
```

如果直接运行二进制，等价命令是：

```bash
export LD_LIBRARY_PATH=/soc/lib:$PWD/io/mindvision/lib/arm64:$PWD/io/hikrobot/lib/arm64:$LD_LIBRARY_PATH
./build_ax650/standard_mpc_se configs/ax650.yaml
```

---

## 5. 运行离线视频测试

把视频拷到板子上，例如 `~/videos/armor.avi`，然后：

```bash
cd ~/Sc_vision_ax650
bash deploy/run_on_board.sh detector_video_test \
  --config-path=configs/ax650.yaml \
  --end-index=300 \
  /home/root/videos/armor.avi
```

只测前 300 帧（`--end-index=300`）；不写 `--end-index` 或写 0 表示跑完整段。
也可以指定起始帧：

```bash
bash deploy/run_on_board.sh detector_video_test \
  --config-path=configs/ax650.yaml \
  --start-index=100 --end-index=400 \
  /home/root/videos/armor.avi
```

终端会逐帧打印：

```text
frame    0  detect_rate=...  (.. / .. frames)  detect_ms=...
...
=== 识别结束: 总识别率 xx.xx%  (n/N 帧), 平均每帧 x.xx ms ===
```

- `detect_rate`：有检测框的帧占比；
- `detect_ms`：这一帧 `YOLO::detect()` 的耗时（预处理 + NPU 推理 + 后处理）；
- 最后一行是整段视频的平均耗时。

测试的是**装甲板**模型（`configs/ax650.yaml` 里 `yolo_name: rp24`），不是大符。
U 盘里的 `buff_video_test/testvideos/armor_sample.avi` 可以直接拿来测；
如果视频分辨率不是 1440×1080，先把 `configs/ax650.yaml` 里的 `use_roi` 改成
`false`，避免 ROI 裁到画面外。

---

## 6. 常见问题

| 现象 | 处理 |
|---|---|
| `Could not find OpenCVConfig.cmake` | 运行 `sudo bash deploy/install_board_deps.sh` |
| `AX Engine not found` | 确认 `/soc/include/ax_engine_api.h` 和 `/soc/lib/libax_engine.so`；或显式传三个路径 |
| `error while loading shared libraries: libax_engine.so` | 用 `deploy/run_on_board.sh`，或手动 `export LD_LIBRARY_PATH=/soc/lib:$LD_LIBRARY_PATH` |
| `Permission denied` 运行脚本 | `chmod +x deploy/*.sh`，或用 `bash deploy/xxx.sh` |
| `detect_rate=0%` | 确认 `rp24_model_path` 是 `.axmodel` 不是 `.xml`；确认 `backend: axengine`；先用视频测试而不是相机 |
| 视频测试没有检测框 | 先确认视频里确实是装甲板；把 `min_confidence` 从 0.75 临时降到 0.3 试 |
| 大符/能量机关没有检测 | AX 构建的 `yolo11_buff_ax.cpp` 目前是空实现；用独立的 `buff_video_test` 测大符模型 |

---

## 7. 和独立大符测试的关系

- 本仓库的 `detector_video_test`：**装甲板**自瞄模型（rp24）的视频测试。
- U 盘 `ax650_transfer/buff_video_test/`：独立的**大符**模型视频测试，
  只做模型前向、画框/关键点、统计延迟，不依赖本仓库。

大符测试的命令：

```bash
cd ~/buff_video_test
cmake -B build -DAX_RUNTIME_ROOT=/soc
cmake --build build --parallel 8
export LD_LIBRARY_PATH=/soc/lib:$LD_LIBRARY_PATH
./build/buff_video_test --model=models/buff.axmodel --video=testvideos/test_video.avi --display
```
