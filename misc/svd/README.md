# misc/svd —— 器件 SVD 文件（调试寄存器视图）

本目录收录上游工程 `hk32f030m-template-main/Misc/SVD/` 的 4 份 SVD（System View Description）
文件，可用于 Keil CMSIS-DAP / OpenOCD / GDB 等调试环境下查看外设寄存器：

| 文件 | 大小 | 对应器件 |
| ---- | ---- | -------- |
| `HK32F030M.svd` | 304 KB | HK32F030M 系列（16KB/32KB Flash 版本） |
| `HK32F0301M.svd` | 309 KB | HK32F0301M 系列 |
| `HK32F0301MxxC.svd` | 389 KB | HK32F0301M 系列（C 版） |
| `HK32F030xMxxA.svd` | 388 KB | HK32F030xMxx 系列（A 版，覆盖更全） |

## 说明

- 另有一份 `misc/HK32F030M.svd`（313 KB）用于 `.vscode/launch.json` 的 Cortex-Debug
  配置（`svdFile` 字段），与下表文件的来源不同、内容不完全一致，故两份都保留。
- SVD 只是描述文件，不参与编译，可按目标芯片自行替换 `launch.json` 中的 `svdFile`。
- 原始出处：HSXP 的 `hk32f030m-template-main` 工程（Apache-2.0，见 `docs/致谢/`）。
