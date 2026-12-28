# gemPkg — Lenovo ThinkBook Plus Gen 5 Hybrid Tab (TB610FU / gem, SM8475)

状态：**2026-12-28 实机已进入 UniXNU 启动菜单**（BootShim → SEC → DXE → 标准 BdsDxe → BDS → UniXNU）；
macOS/XNU 内核与安装尚未验证。最初（2026-12-27）由 `uefi-liuqin`（AFRIOR/uefi-liuqin，Mu-Silicium fork）的
`Platforms/Xiaomi/liuqinPkg` 整体复制并重命名而来（liuqin = 小米平板 6 Pro，同为 SM8475 + WaipioPkg 家族）。
完整证据、照片、日志与构建/刷入方法见
https://github.com/wanweiyang/UniXNU-gem/blob/main/docs/02-uefi-bringup-2026-12-28.md

## 已做的改动

- 名称/标识：`liuqin → gem`、`Liuqin → Gem`、`LIUQIN → GEM`、`Xiaomi → Lenovo`（目录 `Platforms/Lenovo/gemPkg`）
- `gem.dsc`：`PLATFORM_NAME = gem`，新 `PLATFORM_GUID`，SMBIOS = Lenovo / ThinkBook Plus Gen 5 Tab / TB610FU / TB610FU_ROW
- **帧缓冲几何已修正为 2880×1800×32**（liuqin 原始 1800×2880 是错的；证据是
  `elants_spi` 的 `lcm_resolution=<2880 1800>` 与 Dual Samsung 1440×1800×2 panel，以及
  SEC 色带横向错位照片）。`Sec.c` 的 stride/半屏/hex 布局也改用 `PcdFrameBufferWidth/Height`。
- 拉起 BDS：`Include/DXE.inc` 与 `Include/APRIORI.inc` 加入标准 `BdsDxe.inf`
  （原固件只有 QcomBds，DxeCore 会报 `BdsArch Protocol not present!!`）。
- 暂为 bring-up 绕过/禁用：`PlatformSecLib/PlatformSec.c` 的 `ArmSmmuDetach(MdpStreams…)`
  （不改会在 stage0 后卡住）；诊断驱动 `GemIntfProbeDxe`（`MmioRead32(0xAE36000+0xAC)`
  访问未映射地址 0xAE360AC → ArmCpuDxe Data Abort）与 `GemDxeProbeDxe`（旧 1800 几何）
  已从 DSC/FDF 移除。后续需要恢复/实现正确的 SMMU detach，并重新评估这些诊断驱动。
- `FdtBlob/gem.dtb` = 官方固件里的基础 DTB「CapeP SoC」（见 FdtBlob/Source.txt）；板级 overlay（dtbo #16）尚未合并
- `gem.dsc` 中原样保留 liuqin 的开关：`USE_CUSTOM_DISPLAY_DRIVER = 0`、`GEM_VENDOR_HW = 0`、`GEM_VENDOR_USB = 0`、`GEM_USB_DEVICE = 0`、`GEM_BOOT_GUARD = 0`，并用 `# BISECT-OFF GemDispccDxe / GemConsoleDxe` 保持关闭（liuqin 原样）

## 还没做（按优先级）

1. **基线可编译**：把 `uefi-gem` 放进完整 `uefi-liuqin` 树（`git clone` 整仓 + 子模块 `Common/Mu`、`Common/Mu_OEM_Sample`、`Mu_Basecore`、`Silicium-ACPI`、`openssl`），跑 `python gemPkg/DeviceBuild.py`（依赖 `UNIXNU_ROOT` 指向 UniXNU 主仓库）
2. **gem 的 stock UEFI 内存图**：`Library/MemoryMapLib/MemoryMapLib.c` 目前是 liuqin 的内存图（同 SM8475 的 HYP/PIL/FD/Display 都在同一批地址，但 gem 的 `splash_region` 0xB8000000+0x2B00000 恰好一致；仍需 gem 自己 `uefi_a/uefi.elf + uefiplat.cfg` 的 `[MemoryMap]` 核对/替换）
3. **显示**：`Drivers/GemDispccDxe` 是 liuqin 的面板初始化（liuqin 自己的 dsc 里也是 BISECT-OFF）；gem 面板是 `Dual Samsung wqxga video mode dsi panel`（1440×1800×2 = 2880×1800@60，dual-DSI，video 模式，`bl_ctrl_i2c`），需要按 gem 面板重写 Dispcc/DSI 初始化，或先用 SimpleFbDxe（走 ABL 保留的 splash framebuffer）验证出图
4. **按键/GPIO**：`Drivers/GemKeyInputDxe` 的 SPMI 按键（pmic_pwrkey / pmic_resin）沿用 liuqin，PMIC 同为 pm8350 系，大概率可用，待验证
5. **触摸**：UEFI 阶段非必需；内核阶段用 `elants_spi@0`（qupv3_se4_spi，spilevel-gpio pin 9、tsctrl-gpio pin 1）
6. **BootGuard / USB device**：liuqin 原样保留为可选开关（默认 0）

## 关键参考（已下载到 `gem-port/uefi-ref/Platforms/...`）

- `Platforms/Xiaomi/liuqinPkg`（47 文件）与 `Platforms/Nothing/pongPkg`（13 文件）
- 原版仓库：`AFRIOR/uefi-liuqin`（分支 main），本包为 `Platforms/Lenovo/gemPkg` 的覆盖层
