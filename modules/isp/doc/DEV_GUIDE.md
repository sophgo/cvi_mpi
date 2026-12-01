# ISP MW 开发指南

## 目录

- [一、整体背景](#一整体背景)
- [二、代码目录结构](#二代码目录结构)
- [三、主要目录说明](#三主要目录说明)
- [四、各平台编译参与关系](#四各平台编译参与关系)
- [五、核心代码架构](#五核心代码架构)
- [六、关键文件说明](#六关键文件说明)
- [七、ISP 模块插件框架](#七isp-模块插件框架)
- [八、共享内存机制（双系统）](#八共享内存机制双系统)
- [九、cmodel 仿真平台](#九cmodel-仿真平台)
- [十、经验记录](#十经验记录)
- [十一、编码规范（checkpatch）](#十一编码规范checkpatch)

---

## 一、整体背景

### 硬件平台

MARS3 采用双核异构架构：

| 核心 | 型号  | 说明                        |
|------|-------|-----------------------------|
| 大核 | CA53  | 带 MMU，可运行 Linux，支持 32/64bit 两种模式 |
| 小核 | C906L | 无 MMU，只能运行 64bit        |

> **注意**：CA53 配合 C906L 时存在 32bit/64bit 混合的情况，在跨核共享数据结构时需要特别注意对齐和指针大小问题。

### SDK 运行模式

| 模式           | 说明                                                              |
|----------------|-------------------------------------------------------------------|
| 单系统         | 大核跑 Linux，用户业务和多媒体业务均在大核                        |
| 双系统（正常） | 大核跑 Linux，小核跑 AliOS；多媒体业务（ISP）运行在小核           |
| 双系统（快起） | 小核上电即初始化 ISP 完成出图，大核用户业务起来后直接拿图          |

### 代码兼容策略

MARS3 ISP MW 在同一份代码中兼容以上所有模式，通过以下机制实现：

1. **代码拆分**：将可复用部分（主要是模块参数读写）与平台差异部分分离
2. **软链接**：双系统 RTOS 侧/Linux 双系统侧通过软链接复用同一份参数读写代码
3. **Makefile 条件编译**：通过 `OS_TYPE` 等变量控制各目录参与编译的范围

---

## 二、代码目录结构

```
cvi_mpi/modules/isp/
├── algo/                   # 3A 算法（单系统 Linux / 双系统 RTOS 侧参与编译）
│   ├── ae/                 #   AE 算法
│   ├── awb/                #   AWB 算法
│   ├── af/                 #   AF 算法
│   ├── custom_ae/          #   用户自定义 AE
│   ├── custom_awb/         #   用户自定义 AWB
│   └── custom_af/          #   用户自定义 AF
├── algo_dual_os/           # 3A 算法双系统 Linux 侧封装（双系统 Linux 侧参与编译）
│   ├── ae/
│   ├── awb/
│   └── af/
├── common/                 # 公共工具库（所有平台参与编译）
│   ├── clog/               #   轻量级日志系统
│   ├── clog_tcp_client/    #   日志 TCP 客户端
│   ├── isp_ipc_client/     #   ISP IPC 客户端（单系统用）
│   ├── isp_ipc_server/     #   ISP IPC 服务端
│   ├── raw_dump/           #   Raw 数据 dump 工具
│   ├── raw_replay/         #   Raw 数据回放
│   └── ...
├── cv190x/                 # cv190x 芯片特定代码
│   ├── isp/                #   ISP 主体（编译输出 libisp.so）
│   │   ├── inc/            #     内部头文件
│   │   └── src/            #     ISP 核心源码
│   │       └── module_ctrl/#       各 ISP 模块控制 + 参数读写
│   ├── isp_algo/           #   ISP 模块内置 algo（编译输出 libisp_algo.so）
│   ├── isp_dual_os/        #   双系统 Linux 侧 ISP（编译输出 libisp.so）
│   │   └── src/            #     大部分为软链接，指向 isp/src/module_ctrl
│   ├── isp-daemon2/        #   ISP tool daemon（编译输出 libcvi_ispd2.so）
│   ├── isp-tool-daemon-cmodel/ # cmodel 仿真专用 tool daemon
│   ├── teaisp/             #   TEA ISP（AI-based BNR 降噪，单双系统均使用）
│   └── include/            #   对外公开头文件
├── include/                # 公开头文件（对外 API）
├── platform/               # 平台差异代码（各平台独立实现）
│   ├── linux/              #   单系统 Linux 平台
│   ├── dual_os_linux/      #   双系统 Linux 侧平台
│   ├── alios/              #   双系统 AliOS（RTOS）侧平台
│   └── cmodel/             #   cmodel 仿真平台
├── isp.mk                  # 公共 Makefile 变量和 Include 路径
└── Makefile                # 顶层 Makefile
```

---

## 三、主要目录说明

### `algo/` — 3A 算法库

存放 AE（自动曝光）、AWB（自动白平衡）、AF（自动对焦）三个算法的实现，以及用户可替换的自定义版本。

- 单系统 Linux 和双系统 RTOS 侧均直接编译此目录
- 对外输出：`libae.so`、`libawb.so`、`libaf.so`
- 每个算法的主入口文件为 `cvi_ae.c` / `cvi_awb.c` 等，实现了注册到 ISP 的回调接口

### `algo_dual_os/` — 双系统 Linux 侧 3A 封装

双系统架构下，3A 算法本体运行在小核（RTOS），大核 Linux 侧的 `algo_dual_os` 仅是一层封装皮，通过核间通信（IPC/共享内存）调用小核算法结果。

- 头文件部分复用自 `algo/` 目录
- 对外输出：`libae.so`、`libawb.so`、`libaf.so`（接口与单系统一致）

### `common/` — 公共工具

所有平台（单系统、双系统 Linux、RTOS）均参与编译的公共代码：

| 子目录           | 说明                                          |
|------------------|-----------------------------------------------|
| `clog/`          | 轻量日志系统，支持环形缓冲区，跨平台           |
| `isp_ipc_client/`| ISP IPC 客户端，用于单系统 Linux 下的进程间通信 |
| `isp_ipc_server/`| ISP IPC 服务端                                |
| `raw_dump/`      | 抓取 raw 数据功能                              |
| `raw_replay/`    | raw 数据离线回放                               |

### `cv190x/isp/` — ISP 主体

单系统 Linux 与双系统 RTOS 侧编译此目录，输出 `libisp.so`。

#### `src/` 核心文件

| 文件                   | 说明                                                |
|------------------------|-----------------------------------------------------|
| `cvi_isp.c`            | ISP 控制类 API 实现（Init/Run/Stop/SetAttr 等）      |
| `cvi_isp_comm.c`       | ISP 模块参数读写类 API（Get/SetXxxAttr），大小核可复用 |
| `isp_mgr.c`            | ISP 管理器，负责各子模块的 init/SOF/EOF 调度         |
| `isp_mgr_buf.c`        | ISP 共享参数缓冲区管理（单双系统共享内存的核心）       |
| `isp_tun_buf_ctrl.c`   | Tuning buffer（硬件寄存器配置缓冲区）管理             |
| `isp_feature_ctrl.c`   | ISP 模块插件框架，管理所有 ISP 模块的注册和调度        |
| `isp_sts_ctrl.c`       | 统计值（AE/AWB statistics）缓冲区管理                |
| `isp_control.c`        | 设备 fd 和场景信息管理                               |
| `isp_3a.c`             | 3A 算法库注册与调用接口                              |
| `isp_sensor.c`         | sensor 注册、sensor 默认参数管理                     |
| `isp_interpolate.c`    | 参数插值计算工具函数                                 |
| `isp_freeze.c`         | ISP freeze 功能（定格画面）                          |
| `isp_flow_ctrl.c`      | SOF/EOF 事件信号量触发                               |
| `isp_param_default.c`  | 各模块默认参数初始化                                 |

#### `src/module_ctrl/` — 各 ISP 模块

每个 ISP 模块（如 BLC、BNR、DRC 等）拆分为三个文件：

| 文件                       | 说明                                               |
|----------------------------|----------------------------------------------------|
| `isp_xxx_ctrl.h`           | 模块数据结构和函数声明                               |
| `isp_xxx_ctrl.c`           | 模块**控制逻辑**：每帧的 preprocess/postprocess、插值、寄存器写入 |
| `isp_xxx_ctrl_param.c`     | 模块**参数读写**：GetAttr/SetAttr API 实现，大小核代码完全一样，可复用 |

已实现的 ISP 模块列表（ISP pipeline 顺序）：

```
MLSC → BLC → LBLC → TEAISP_BNR → WB Gain → FSHDR → DPC → Crosstalk
→ BNR → RLSC → DRC → Demosaic → PreSharpen → PFR → CCM → RGBGamma
→ CLUT → CSC → LDCI → DCI → TNR → CNR → Sharpen → CA → CA2 → YContrast → Mono
```

### `cv190x/isp_algo/` — ISP 模块内置 Algo

每个 ISP 模块的自动调节算法（区别于 3A 算法），基于当前帧统计值和 IQ 参数自动计算模块的最优参数。

- 对外输出：`libisp_algo.so`
- 文件命名规则：`isp_algo_xxx.c`，与 `module_ctrl/` 中的模块一一对应

### `cv190x/isp_dual_os/` — 双系统 Linux 侧 ISP

双系统架构下，大核 Linux 侧的 ISP 封装层：

- `src/module_ctrl/` 中的文件大部分是指向 `cv190x/isp/src/module_ctrl/` 的**软链接**，即复用参数读写代码
- `cvi_isp_comm.c` 也是软链接，指向 `cv190x/isp/src/cvi_isp_comm.c`
- `isp_interpolate.c/.h` 是软链接，指向 `cv190x/isp/src/isp_interpolate.c/.h`（供 `teaisp_bnr_mod` 等模块在大核侧使用）
- 新增 `isp_mgr_buf.c`（双系统版），负责通过核间通信从小核获取共享内存地址
- 对外输出：`libisp.so`（接口与单系统一致）

### `cv190x/isp-daemon2/` — ISP Tool Daemon

连接 PQ Tool（调参工具）的桥接层：

- 基于 `libuv` 提供网络服务，接受来自 PC 端 PQ Tool 的连接
- 接收 PQ Tool 的 JSON 指令，调用对应的 ISP/VI/VPSS API
- 支持 raw 抓图、raw 回放、参数读写、事件推送等功能
- 对外输出：`libcvi_ispd2.so`
- 单系统和双系统 Linux 侧均参与编译

### `cv190x/isp-tool-daemon-cmodel/` — cmodel 仿真专用 Daemon

用于 cmodel PC 仿真环境下代替 `isp-daemon2` 的工具层，提供：

- `adapter/src/sdk_adapter.c`：虚拟实现 SDK 依赖（`CVI_SYS_*`、`CVI_VI_*` 等）
- `cmodel/`：调用 cmodel 二进制进行 RAW→YUV 仿真
- `adapter/src/cvi_cmodel.c`：cmodel 核心控制逻辑

### `cv190x/teaisp/` — TEA ISP AI 降噪

基于 TPU（bmruntime）的 AI 降噪（BNR）模块，单双系统均使用此目录：

- 对外输出：`libteaisp.so`
- 通过统一的 `CVI_VI_AiIspCfg` / `CVI_VI_AiIspInfo` API 与 VI 驱动交互，单双系统 API 相同，无需平台分离

### `platform/` — 平台差异代码

各平台中实现完全不同的代码统一放在此目录：

| 子目录           | 参与编译平台        | 关键文件                         | 说明                                    |
|------------------|---------------------|----------------------------------|-----------------------------------------|
| `linux/`         | 单系统 Linux        | `cvi_isp_linux.c`                | ISP Init/Run 线程主循环，ioctl 真实实现  |
| `dual_os_linux/` | 双系统 Linux 侧     | `cvi_isp_dual_os_linux.c`、`isp_dual_os_modules.c` | ISP Init/Run；大核模块注册表，新增大核模块仅需在此加一行 |
| `alios/`         | 双系统 RTOS 侧      | `cvi_isp_alios.c`                | AliOS 下的 ISP 主循环                   |
| `cmodel/`        | cmodel 仿真         | `cvi_isp_cmodel.c`、`isp_ioctl.c`| 虚拟 ioctl，模拟统计值填充               |

---

## 四、各平台编译参与关系

| 主要目录                      | 单系统 Linux | 双系统 Linux 侧 | 双系统 RTOS 侧 | 输出产物             |
|-------------------------------|:------------:|:---------------:|:--------------:|----------------------|
| `algo/`                       | ✅           | ❌              | ✅             | libae/awb/af.so      |
| `algo_dual_os/`               | ❌           | ✅              | ❌             | libae/awb/af.so      |
| `common/`                     | ✅           | ✅              | ✅             | —                    |
| `cv190x/isp/src/`             | ✅           | ❌              | ✅             | libisp.so            |
| `cv190x/isp/src/module_ctrl/` | ✅           | ❌（软链接复用） | ✅             | libisp.so            |
| `cv190x/isp_algo/`            | ✅           | ❌              | ✅             | libisp_algo.so       |
| `cv190x/isp_dual_os/`         | ❌           | ✅              | ❌             | libisp.so            |
| `cv190x/teaisp/`              | ✅           | ✅              | ❌             | libteaisp.so         |
| `cv190x/isp-daemon2/`         | ✅           | ✅              | ❌             | libcvi_ispd2.so      |
| `platform/linux/`             | ✅           | ❌              | ❌             | libisp.so 的一部分   |
| `platform/dual_os_linux/`     | ❌           | ✅              | ❌             | libisp.so 的一部分   |
| `platform/alios/`             | ❌           | ❌              | ✅             | libisp.so 的一部分   |
| `platform/cmodel/`            | ❌           | ❌              | ❌（仿真专用）  | libisp.so 的一部分   |

---

## 五、核心代码架构

### ISP 整体分层

```
┌────────────────────────────────────────────────────────┐
│                    用户 App                             │
└──────────────────────────┬─────────────────────────────┘
                           │
┌──────────────────────────▼─────────────────────────────┐
│              ISP Public API (cvi_isp.h)                 │
│  ┌──────────────────┐   ┌──────────────────────────┐   │
│  │  控制类 API       │   │  模块参数读写类 API        │   │
│  │  (cvi_isp.c)     │   │  (cvi_isp_comm.c)        │   │
│  └────────┬─────────┘   └──────────┬───────────────┘   │
└───────────┼──────────────────────  │ ───────────────────┘
            │                        │
    ┌───────▼───────┐        ┌───────▼──────────┐
    │  核间通信/IPC  │        │   共享内存访问    │
    │（控制命令）    │        │（参数读写，免IPC） │
    └───────┬───────┘        └───────┬──────────┘
            │                        │
    ┌───────▼────────────────────────▼──────────┐
    │              小核 ISP 实现                  │
    │    (isp_mgr → module_ctrl → isp_algo)      │
    └────────────────────────────────────────────┘
```

> 单系统架构下不存在核间通信层，模块参数读写和控制类 API 均直接在本核执行。

### ISP 主循环（单系统 Linux）

```
CVI_ISP_Run()  [cvi_isp_linux.c]
    │
    ├── 等待 SOF 事件（硬件中断驱动）
    │       └── isp_mgr_pre_sof() → 各模块 MOD_CMD_PREFE_SOF
    │
    ├── 等待 EOF 事件
    │       ├── isp_mgr_pre_eof() → 各模块 MOD_CMD_PREFE_EOF
    │       ├── 3A 算法执行（AE/AWB/AF callback）
    │       ├── isp_mgr_post_sof() → 各模块 MOD_CMD_POST_SOF
    │       └── isp_mgr_post_eof() → 各模块 MOD_CMD_POST_EOF
    │               └── 各模块 postprocess → 写 tuning buffer → ioctl 下发硬件
    │
    └── 循环
```

### ISP 初始化流程

```
CVI_ISP_MemInit()
    └── isp_mgr_buf_init()  ← 分配共享参数内存（libisp 核心）

CVI_ISP_Init()
    ├── isp_mgr_init()
    │   ├── isp_tun_buf_ctrl_init()   ← 初始化 tuning buffer
    │   ├── isp_feature_ctrl_init()   ← 注册所有 ISP 模块
    │   ├── isp_sts_ctrl_init()       ← 初始化统计值缓冲
    │   ├── isp_3aLib_init()          ← 注册 AE/AWB/AF 算法库
    │   ├── isp_iqParam_addr_initDefault() ← 各模块默认参数
    │   └── isp_sns_info_init()       ← Sensor 信息初始化
    └── （平台相关初始化）
```

---

## 六、关键文件说明

### API 层

| 文件                                  | 说明                                                         |
|---------------------------------------|--------------------------------------------------------------|
| `cv190x/isp/src/cvi_isp.c`           | ISP 控制类 API：Init/Exit/Run/Stop/SetPubAttr 等             |
| `cv190x/isp/src/cvi_isp_comm.c`      | 模块参数读写 API：GetXxxAttr/SetXxxAttr，大小核代码一致可复用 |
| `platform/linux/src/cvi_isp_linux.c` | 单系统 Linux：ISP 主循环线程、SOF/EOF 等待                    |
| `platform/dual_os_linux/src/cvi_isp_dual_os_linux.c` | 双系统 Linux 侧：ISP API 封装，通过 msg 调用小核  |
| `platform/alios/src/cvi_isp_alios.c` | AliOS 侧：ISP 主循环                                         |
| `platform/cmodel/src/cvi_isp_cmodel.c` | cmodel 仿真入口                                            |

### 核心管理

| 文件                              | 说明                                                        |
|-----------------------------------|-------------------------------------------------------------|
| `cv190x/isp/src/isp_mgr.c`       | ISP 管理器，调度各模块 SOF/EOF 回调                          |
| `cv190x/isp/src/isp_mgr_buf.c`   | 共享参数内存管理：分配、cache 刷新、模块参数地址映射          |
| `cv190x/isp/src/isp_feature_ctrl.c` | 模块插件框架，持有 `isp_module_ctrl` 函数表，统一调度       |
| `cv190x/isp/src/isp_tun_buf_ctrl.c` | Tuning buffer（前/后处理硬件配置）管理，双 buffer 乒乓      |
| `cv190x/isp/src/isp_sts_ctrl.c`  | AE/AWB 统计值缓冲管理                                        |

### 平台抽象

| 文件                                    | 说明                                              |
|-----------------------------------------|---------------------------------------------------|
| `platform/linux/src/isp_ioctl.c`       | 真实 ioctl 实现，向 VI 驱动下发寄存器配置          |
| `platform/linux/src/isp_compat_layer.c`| 获取线程 TID 等平台差异封装                         |
| `platform/cmodel/src/isp_ioctl.c`      | 虚拟 ioctl，提供虚拟 tuning buffer 和统计值空间    |
| `platform/linux/src/isp_feature_ctrl_platform.c` | 单系统 Linux：向 `isp_feature_ctrl` 注册平台特定模块（`teaisp_bnr_mod` 等） |
| `platform/alios/src/isp_feature_ctrl_platform.c` | AliOS：空实现，RTOS 侧不注册大核专有模块 |
| `platform/dual_os_linux/src/isp_dual_os_modules.c` | 双系统大核：`g_isp_dual_os_mods[]` NULL 结尾注册表，列出所有在大核运行的 ISP 模块 |

### 3A 算法

| 文件                         | 说明                                     |
|------------------------------|------------------------------------------|
| `algo/ae/cvi_ae.c`           | AE 算法主入口，实现注册到 ISP 的回调接口  |
| `algo/ae/aealgo.c`           | AE 核心算法逻辑                           |
| `algo/ae/ae_param.c`         | AE 参数管理                              |
| `algo/awb/cvi_awb.c`         | AWB 算法主入口                            |
| `algo/af/cvi_af.c`           | AF 算法主入口                             |
| `cv190x/isp/src/isp_3a.c`   | ISP 侧 3A 库注册、调用与统计值分发        |

### ISP Tool Daemon

| 文件                                         | 说明                                      |
|----------------------------------------------|-------------------------------------------|
| `cv190x/isp-daemon2/src/cvi_ispd2.c`        | Daemon 主入口，libuv 服务初始化            |
| `cv190x/isp-daemon2/src/cvi_ispd2_message.c`| JSON 消息协议解析                          |
| `cv190x/isp-daemon2/src/cvi_ispd2_callback_funcs_isp.c` | ISP 参数读写回调（响应 PQ Tool） |
| `cv190x/isp-daemon2/src/cvi_ispd2_callback_funcs_apps_rawreplay.c` | raw 回放功能   |

---

## 七、ISP 模块插件框架

每个 ISP 模块通过实现 `isp_module_ctrl` 接口接入框架：

```c
// 定义于 isp_feature_ctrl.h
struct isp_module_ctrl {
    CVI_S32 (*init)(VI_PIPE);
    CVI_S32 (*uninit)(VI_PIPE);
    CVI_S32 (*suspend)(VI_PIPE);
    CVI_S32 (*resume)(VI_PIPE);
    CVI_S32 (*ctrl)(VI_PIPE, enum isp_module_cmd, CVI_VOID *input);
};

// ctrl 支持的命令枚举（isp_module_cmd）
// MOD_CMD_PREFE_SOF / MOD_CMD_PREFE_EOF  — pre-raw 前端 SOF/EOF
// MOD_CMD_PREBE_SOF / MOD_CMD_PREBE_EOF  — pre-raw 后端 SOF/EOF
// MOD_CMD_POST_SOF  / MOD_CMD_POST_EOF   — post-raw SOF/EOF
// MOD_CMD_SET_MODCTRL / MOD_CMD_GET_MODCTRL — 模块参数设置/获取
```

以 BLC 模块为例（`module_ctrl/isp_blc_ctrl.c`）：

```c
const struct isp_module_ctrl blc_mod = {
    .init    = isp_blc_ctrl_init,
    .uninit  = isp_blc_ctrl_uninit,
    .suspend = isp_blc_ctrl_suspend,
    .resume  = isp_blc_ctrl_resume,
    .ctrl    = isp_blc_ctrl_ctrl   // 根据 cmd 分发到 preprocess/postprocess
};
```

每帧处理流程（以 `post_eof` 为例）：

```
isp_blc_ctrl_ctrl(MOD_CMD_POST_EOF)
    └── isp_blc_ctrl_post_eof()
            ├── isp_blc_ctrl_preprocess()   // 从共享内存读参数，做插值
            └── isp_blc_ctrl_postprocess()  // 将结果写入 tuning buffer
```

### 平台特定模块注册

`isp_feature_ctrl.c` 中有一处平台钩子，由各平台的 `isp_feature_ctrl_platform.c` 提供实现：

```c
// 在 isp_feature_ctrl_init() 中调用
void isp_feature_ctrl_platform_init(const struct isp_module_ctrl **mods);
```

- **单系统 Linux**（`platform/linux/src/isp_feature_ctrl_platform.c`）：将 `teaisp_bnr_mod` 写入 `mods[ISP_IQ_BLOCK_TEAISP_BNR]`
- **AliOS**（`platform/alios/src/isp_feature_ctrl_platform.c`）：空实现，RTOS 不运行 TPU 相关模块

> **设计原因**：`isp/src/` 整个目录被 AliOS 通过软链接共享，`isp_feature_ctrl.c` 同时被 Linux 和 RTOS 编译。通过平台钩子函数代替 `#ifdef ALIOS_ISP` 宏，保持共享文件的平台无关性。

### 双系统大核模块注册表

需要在双系统大核侧独立运行（不走小核 ISP 主循环）的模块，集中注册在 `platform/dual_os_linux/src/isp_dual_os_modules.c`：

```c
const struct isp_module_ctrl *g_isp_dual_os_mods[] = {
    &teaisp_bnr_mod,
    NULL,  // sentinel
};
```

`cvi_isp_dual_os_linux.c` 遍历此数组完成 init/ctrl/uninit，不硬编码任何模块名。新增大核模块时只需在此数组中追加一行。

---

## 八、共享内存机制（双系统）

双系统下 ISP 模块参数读写通过共享内存实现，避免每次参数 Get/Set 都走核间通信：

```
小核初始化时：
    isp_mgr_buf_init() → 分配 struct isp_shared_buffer 大小的 ion 内存
    所有模块参数结构体（ISP_XXX_ATTR_S）均映射在此内存块内

大核初始化时：
    通过核间通信向小核查询该内存块的物理地址
    调用 CVI_SYS_MmapCache() 映射到大核虚拟地址空间
    之后大核的 GetXxxAttr/SetXxxAttr 直接读写此内存
```

**跨核数据结构注意事项**（CA53 32/64bit + C906L 64bit）：

1. 所有共享结构体使用 `__attribute__((aligned(8)))` 显式指定对齐
2. 共享结构体中禁止使用原生指针，需扩展为 `CVI_U64` 统一大小
3. 大核使用 non-cache 映射，牺牲少量性能换取一致性；小核定期调用 `cache flush`

---

## 九、cmodel 仿真平台

自 MARS3 开始，ISP MW 支持在 PC 上进行纯软件仿真（无需硬件）：

### 仿真架构

```
PC (Linux x86)
├── ISP MW (libisp.so，交叉编译或本地编译)
│   └── platform/cmodel/ 提供虚拟 ioctl
├── cmodel bin（硬件行为仿真，处理 RAW → YUV）
└── isp-tool-daemon-cmodel（连接 PQ Tool）
    └── adapter/src/sdk_adapter.c （虚拟 CVI_SYS_*/CVI_VI_* API）
```

### 关键虚拟化点

| 组件                    | 真实实现            | cmodel 虚拟实现                        |
|-------------------------|---------------------|----------------------------------------|
| ioctl（tuning buffer）  | 向 VI 驱动下发      | `platform/cmodel/src/isp_ioctl.c` 提供虚拟地址空间 |
| ioctl（统计值）         | 从 VI 驱动读取      | 由 cmodel 填充统计值内存               |
| `CVI_SYS_IonAlloc`      | 申请 ion 物理内存   | `calloc` 替代，物理地址 = 虚拟地址     |
| `CVI_VI_*` 等 SDK API   | 真实 VI/VPSS 驱动   | `sdk_adapter.c` 中的空实现/stub        |

### 用途

- 提前开发和验证新 ISP 版本的 MW 功能，无需等待硬件
- 结合 cmodel bin 验证从 RAW 到 YUV 的完整 IQ 效果
- PQ Tool 可在 PC 上直接调参并实时预览仿真结果

---

## 十、经验记录

本节记录开发过程中积累的坑和最佳实践，供后续开发者参考。

### 1. 目录隔离优于宏条件编译

**场景**：某个源文件（如 `isp_feature_ctrl.c`）需要在不同平台执行不同逻辑。

**错误做法**：
```c
#ifndef ALIOS_ISP
    [ISP_IQ_BLOCK_TEAISP_BNR] = &teaisp_bnr_mod,
#endif
```

**正确做法**：抽出平台钩子函数，由 `platform/<platform>/src/` 下各自的 `.c` 文件实现。共享文件只调用接口，不感知平台。

**原因**：`isp/src/` 整个目录被 AliOS 通过软链接共享（见 `cvi_mw_isp/src -> cvi_mpi/modules/isp/cv190x/isp/src`），此目录下的任何文件同时被 Linux 和 RTOS 编译器处理。宏容易在两端不对称，目录隔离是更健壮的方式。

### 2. 软链接目录的构建注意事项

- `find -type f` **不会**遍历通过软链接引入的文件，Makefile 中应使用 `wildcard *.c` 代替
- 在软链接目录（如 `isp_dual_os/src/`）中新增功能时，若该文件不是从原始目录软链接来的，需要手动检查是否缺少依赖的源文件，并补充对应软链接（如 `isp_interpolate.c/.h`）

### 3. `ISP_IPC_CLIENT` 宏的使用边界

`-DISP_IPC_CLIENT` 在编译 `libisp_ipc_client`（`common/isp_ipc_client/`）时定义，用于区分**构建角色**（作为 IPC 客户端库 vs. 完整 ISP daemon），不是平台区分。

以下代码需要用 `#ifndef ISP_IPC_CLIENT` 保护：
- 依赖 `libteaisp`（`teaisp_bnr_ctrl_*`）的调用
- 依赖 `isp_feature_ctrl`（`isp_feature_ctrl_init/uninit`）的调用
- `g_isp_thread_run` 等 daemon 状态变量

原因：`libisp_ipc_client` 不链接 `libteaisp`，不需要也不应该包含这些代码。

### 4. VI 驱动 AI ISP API 统一

`CVI_VI_AiIspCfg` / `CVI_VI_AiIspInfo` 在单双系统下行为一致，`teaisp_bnr_helper_wrap.c` 直接调用即可，无需平台差异封装层。因此 `teaisp_dual_os/` 目录不再需要，单双系统均编译 `cv190x/teaisp/`。

### 5. 双系统大核新增 ISP 模块的步骤

若未来需要将更多 ISP 模块从小核迁移到大核运行：

1. 在 `cv190x/isp_dual_os/src/` 中补充该模块所需但缺少的软链接（参考 `isp_interpolate.c` 的做法）
2. 在 `platform/dual_os_linux/src/isp_dual_os_modules.c` 的 `g_isp_dual_os_mods[]` 数组中追加 `&xxx_mod`
3. 检查该模块是否依赖仅大核可访问的资源（如 TPU），若依赖则确认对应 VI/驱动 API 是否已统一，若未统一则参考目录隔离模式处理

---

## 十一、编码规范（checkpatch）

本项目提交前须通过 `checkpatch.pl` 检查，以下是曾经触发的规则，编码时应主动避免。

### 1. 日志中禁止硬编码函数名

**规则**：`Prefer using '"%s...", __func__' to using 'func_name', this function's name, in a string`

**错误写法**：
```c
ISP_LOG_INFO("teaisp_vi_driver_init stub, pipe: %d\n", ViPipe);
```

**正确写法**：
```c
ISP_LOG_INFO("%s stub, pipe: %d\n", __func__, ViPipe);
```

**原因**：函数改名时硬编码字符串不会自动更新，`__func__` 始终与实际函数名一致。

### 2. 变量声明必须在代码块顶部，且声明块后须有空行

**规则**：
- `need consistent spacing around '*' (ctx:WxV)`：指针变量在语句之后才出现，checkpatch 判断其为"语句中间的声明"
- `Missing a blank line after declarations`：声明块末尾与第一条可执行语句之间缺少空行

**错误写法**：
```c
while (...) {
    CVI_S32 ret = CVI_ISP_GetVDTimeOut(...);  // 先执行了语句

    if (ret != CVI_SUCCESS)
        continue;

    ISP_CTX_S *pstIspCtx = NULL;       // 声明出现在语句之后 → WxV ERROR
    ISP_GET_CTX(ViPipe, pstIspCtx);
    ISP_ALGO_RESULT_S algoResult;       // 无空行 → Missing blank line WARNING
    memset(&algoResult, 0, sizeof(algoResult));
}
```

**正确写法**：所有声明置于代码块顶部，声明与第一条可执行语句之间加一个空行：
```c
while (...) {
    ISP_CTX_S *pstIspCtx = NULL;
    ISP_ALGO_RESULT_S algoResult;
    CVI_S32 ret;

    ret = CVI_ISP_GetVDTimeOut(...);
    if (ret != CVI_SUCCESS)
        continue;

    ISP_GET_CTX(ViPipe, pstIspCtx);
    memset(&algoResult, 0, sizeof(algoResult));
}
```

**要点**：声明与初始化可以合并（`CVI_S32 ret = 0;`），但若初始化依赖函数调用结果，应将声明和赋值分开，先声明再赋值。
