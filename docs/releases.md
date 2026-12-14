# 独立模块发版记录

KernelSU 模块与原 LSPosed APK 的版本编号独立。核对时，原项目最近正式 [GitHub Release](https://github.com/lm060719/io.mo.glassmic/releases/tag/25-1.4.6) 为 1.4.6（2026-10-11）。独立模块后来配置了远程仓库 `lm060719/glassmic-module`，2026-10-18 核对时远程没有标签，也没有 Release；本地同样没有标签。

模块最初以已交付并安装的 0.1.0 为基准，后续构建追加第四段修订号。2026-12-03 按用户指定将正式版本更新为 0.1.2。内部 versionCode 单独递增。

| 版本 | versionCode | 记录 |
|---|---:|---|
| 0.1.0 | 1 | 2026-10-13 初版交付并安装；ZIP SHA-256 为 0c9945d0dd6474dbb373c76b259e54b1020db29c92f02097e32aed7e381ca250 |
| 0.1.0.1 | 3 | 2026-10-14 本地/隔离测试构建，未作为此次最终更新交付；该修订号已占用 |
| 0.1.0.2 | 4 | 本地构建包；安装前校验发现 Windows CRLF 换行，未安装；该修订号已占用 |
| 0.1.0.3 | 5 | 已安装并按用户许可重启；播放时钟、FLAC 文件选择、直接导入、SELinux 权限修复生效，微信 AAudio/OpenSL 初始化通过 |
| 0.1.0.4 | 6 | 已安装并按用户许可重启；补齐 Android 17 AudioRecord 字段改名兼容；用户取消旧版 LSPosed GlassMic 后，微信录音恢复且新版实际取音计数增长 |
| 0.1.0.5 | 7 | 2026-10-15 本地构建包，未安装；去掉录音后端 `thread_local`（emutls 在回调线程首次访问时分配内存并加锁），改用固定读取池，构建时检查 TLS。ZIP SHA-256 为 b4520ad75cd734b8d6d796494cdeed8f2d65e627edb68e6105b5403795e891ec；root 实机复验待完成，验证情况见[验证记录](validation.md) |
| 0.1.0.6 | 8 | 2026-10-15 已安装到 25019PNF3C，并按用户许可重启生效；已安装文件哈希与构建一致，微信 hook mask 15、stage 3；在 0.1.0.5 基础上附带 ShadowHook 的 `libshadowhook_nothing.so`，并在 Zygote 的 preAppSpecialize 阶段按描述符加载、初始化 ShadowHook，hook 不再依赖 ROM 自带该库。ZIP SHA-256 为 7fd149ec4eb3518fa4d9776b3686b5a9027ff0840a6134a1b68f17fed6237da2；Mi 9T 和主测试机 25019PNF3C 的 root 隔离测试全部通过 |
| 0.1.0.7 | 9 | 2026-10-16 本地构建包，未安装；WebUI 增加中英文切换（右上角按钮，选择保存在 WebView 本地存储，首次按系统语言），界面、诊断信息和原生/TTS 返回的已知错误均有英文；模块描述改为中英双语。原生仅改版本号。从 main（afd6168）构建，两次重复构建结果一致，ZIP SHA-256 为 e833babaa1055e8cf651966f2c490e588189bd014b2f58693cd2180b1e790869（合并前同源码的本地构建 81e1776627124a528a90190e03629fe5f41a1aa17ea3a846bc2d15af44122431 已被覆盖，未安装、未交付） |
| 0.1.0.8 | 10 | 2026-10-18 本地构建包，未安装。分配前核对：远程与本地均无标签和 Release，`dist` 最新为 0.1.0.7，测试机已安装 0.1.0.6。新增控制中心媒体卡片：`bin/glassmic-media.jar`（overlay/*.java）由 `app_process` 运行；WebUI「设置」中的开关保存到 `/data/adb/glassmic/media-card.conf`，开机后由 `service.sh` 启动的 `bin/media-card.sh` 监督卡片进程；使用专用低重要性通知渠道 `glassmic.media`，卸载时删除。构建新增 16 KiB LOAD 对齐检查。原生仅改版本号。两次构建结果一致，ZIP SHA-256 为 90bca02a131723053faa240a82cebe49d23bce6c28b9c42bbdf3673e469aa49e，与主测试机最后一次隔离自动测试所用文件相同（构建自提交前的工作区；用户手动检查拖动与应用名时的构建仅 media-card.sh 一处换行不同） |
| 0.1.0.9 | 11 | 2026-10-18 本地构建包，未安装。分配前核对：远程与本地均无标签和 Release，`dist` 最新为 0.1.0.8，测试机已安装 0.1.0.6。WebUI「生效应用」列表显示应用名（KernelSU 管理器的 `getPackagesInfo`，取不到时显示包名，包名作为副标题），可按应用名或包名搜索，已勾选的应用排在前面（勾选后在下次刷新列表时移动）。原生仅改版本号。两次构建结果一致，ZIP SHA-256 为 83bd00a795be44979d71545c1d33d637914537450fc6ed490ec47526a830b134 |
| 0.1.0.10 | 12 | 2026-11-15 本地构建，未安装。分配前核对 GitHub 最新正式 Release 为 0.1.0.9（2026-10-24），本地交付修订已至 0.1.0.9；保留 0.1.0 基准递增第四段。新增文件音频与真实麦克风混音、人声音量控制、持久化设置与旧后端能力提示；APP 1.5.1.2、悬浮窗及 WebUI 共用模块设置。本机构建、生产 Reader 回归和模拟 WebUI 检查通过，无 ADB 真机，未执行真机验证。ZIP SHA-256：a5584e9168f5c2eecc6c77062c0a3647d573e0e6973c6799844a47cfb5622e14。 |
| 0.1.0.11 | 13 | 2026-11-16 本地构建，未安装。正式基准仍为 0.1.0，正式 Release 最新为 0.1.0.9；已生成 .10，故递增至 .11。新增 APP 1.5.1.3 实时 PCM 接入、暂停丢弃积压、断流回真麦及 WebUI 实时状态。本机回归与构建通过；新增真机 socket 测试仅编译，未运行。ZIP SHA-256：5818bc6b3db9f88f45376829874b67d09ef58542d8c3f4c9428b68099d718e5e。 |
| 0.1.2 | 14 | 2026-12-03 [GitHub Release](https://github.com/lm060719/glassmic-module/releases/tag/0.1.2)。包含 0.1.0.9 之后的人声混音和音乐 APP 实时接入。本机打包、Reader 混音和实时缓冲回归通过，真机验证待完成。ZIP SHA-256：2fea6edc2b5ad6afce90728fd90dc0f3237320e3d9e19eb665624433781049fc。 |

本地修订 0.1.2.1（versionCode 15）支持文件和实时双声道，保留旧客户端的单声道接入。正式版 [0.1.3](https://github.com/lm060719/glassmic-module/releases/tag/0.1.3)（versionCode 16）搭配 APP 1.5.4 支持双声道。后续修订从 0.1.3.1 继续。早期临时生成的 0.1.1 已废弃。
