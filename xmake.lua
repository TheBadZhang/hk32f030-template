--!A cross-platform build utility based on Lua
--
-- HK32F030M_SDK 顶层构建脚本
-- 工具链：GNU Arm Embedded Toolchain（arm-none-eabi-gcc），使用 xmake 内置 cross 平台
-- 用法：
--   xmake f -m debug/release          选择构建模式
--   xmake f --device=HK32F030MF4P6    选择目标器件（决定链接脚本）
--   xmake f -p cross -a arm --cross=arm-none-eabi-  设置交叉编译器前缀
--                                     工具已加入系统 PATH 时可直接生效；
--                                     也可配合 --sdk=<工具链根目录> 指定查找路径
--   xmake                            构建全部目标（app + 全部例程，各目标直接编译全部 SDK 源码）
--   xmake <target>                   构建单个目标（如 xmake 01_led_blink）
--   产物：build/<mode>/bin/<target>/<target>.elf|.bin|.hex
--
set_project("HK32F030M_SDK")
set_version("0.1.0")
set_xmakever("3.0.0")

-- 平台与架构
set_plat("cross")
set_arch("arm")

-- 全局策略：显示链接器完整输出（否则 -Wl,--print-memory-usage 的输出
-- 会被 xmake 当作链接过程噪音吞掉，构建日志看不到 Memory region 表格）
set_policy("build.linker.output", true)

-- 编译器：使用 xmake 内置 cross 工具链
--   xmake f -p cross -a arm --cross=arm-none-eabi-
--   工具已加入系统 PATH 时可直接生效；也可配合 --sdk=<工具链根目录> 指定查找路径

-- ============================================================================
-- 选项：目标器件
-- ============================================================================
option("device")
    set_default("HK32F030MF4P6")
    set_showmenu(true)
    set_description("Target device: HK32F030MF4P6 (16K/2K), HK32F0301MF4P6 (16K/4K), HK32F030MF6U7A (32K/4K), ...")
option_end()

-- ============================================================================
-- 选项：printf 浮点支持（mpaland printf 的 %f/%e/%g）
--   用法：xmake f --enable_printf_float=y
--   说明：auto（默认）时 32KB FLASH 器件自动开启，16KB 器件关闭以省空间
--         开启后体积增加约 4~5KB，且不受 newlib 影响
-- ============================================================================
option("enable_printf_float")
    set_default("auto")
    set_showmenu(true)
    set_values("y", "n", "auto")
    set_description("mpaland printf float: y=on n=off auto=32KB-on/16KB-off")
option_end()

-- ============================================================================
-- 选项：烧录器（jlink / pyocd）
--   用法：xmake f --flasher=jlink  或  xmake f --flasher=pyocd
-- ============================================================================
option("flasher")
    set_default("jlink")
    set_showmenu(true)
    set_values("jlink", "pyocd", "none")
    set_description("Programmer: jlink or pyocd (none to disable)")
option_end()

-- ============================================================================
-- 选项：JLink.exe 路径（缺省自动在常见路径/PATH 中查找）
-- ============================================================================
option("jlinkexe")
    set_showmenu(true)
    set_description("Path to JLink.exe (auto-detect if not set)")
option_end()

-- ============================================================================
-- 选项：pyocd 路径（缺省使用 PATH 中的 pyocd）
-- ============================================================================
option("pyocdexe")
    set_showmenu(true)
    set_description("Path to pyocd executable (default: pyocd in PATH)")
option_end()

-- ============================================================================
-- 工具函数：根据器件选择链接脚本（仅返回 startup/linker 目录下的文件名）
-- ============================================================================
function sdk_get_ldscript(device)
    -- A 系列：数字 6 表示 32KB FLASH，数字 4 表示 16KB FLASH，均带 4KB SRAM
    if device:match("A$") then
        if device:find("6") then
            return "hk32f030m_flash_32k_4k.ld"
        end
        return "hk32f030m_flash_16k_4k.ld"
    end
    -- HK32F0301M 系列：16KB FLASH / 4KB SRAM
    if device:find("HK32F0301M") then
        return "hk32f030m_flash_16k_4k.ld"
    end
    -- HK32F030M 系列（默认）：16KB FLASH / 2KB SRAM
    return "hk32f030m_flash_16k_2k.ld"
end

-- 工具函数：根据器件获取 FLASH 大小（KB）
function sdk_get_flash_kb(device)
    if device:match("A$") then
        return device:find("6") and 32 or 16
    end
    return 16
end

-- 公共编译参数
sdk_cpu_flags   = { "-mcpu=cortex-m0", "-mthumb", "-mfloat-abi=soft" }
sdk_opt_flags   = { "-ffunction-sections", "-fdata-sections" }
-- -Wno-unused-function：抑制官方固件库头文件中 static 声明未定义的噪音警告
sdk_warn_flags  = { "-Werror", "-Wall", "-Wextra", "-Wno-unused-function", "-Wno-unused-parameter", "-Wno-unused-variable", "-Wno-unused-but-set-variable" }

-- 公共头文件搜索路径（绝对路径，避免子目录解析歧义）
sdk_incdirs = {
    path.join("$(projectdir)/sdk/include"),
    path.join("$(projectdir)/sdk/cmsis/core"),
    path.join("$(projectdir)/sdk/cmsis/device/include"),
    path.join("$(projectdir)/sdk/hklib/inc"),
    path.join("$(projectdir)/sdk/bsp"),
    -- 第三方库：mpaland printf / SEGGER RTT / FIFO
    path.join("$(projectdir)/sdk/third_party/printf"),
    path.join("$(projectdir)/sdk/third_party/rtt"),
    path.join("$(projectdir)/sdk/third_party/rtt/Config"),
    path.join("$(projectdir)/sdk/third_party/fifo"),
}

-- 器件宏定义（寄存器映射与器件名解耦：一律使用 F4P6 定义）
sdk_defines = { "HK32F030MF4P6" }

-- ============================================================================
-- 创建固件目标（可执行 ELF + bin + hex）
--   将所有 SDK 源码（固件库 + CMSIS + BSP）与例程源码放在同一 target 中编译，
--   所有源文件统一开启 -O2 -flto，实现全量跨文件 LTO 优化
--   （代价：每个目标都会编译一遍 SDK 源码，但可得到最优的代码体积）
--   name     ：目标名
--   srcdir   ：应用源码目录（含 main.c 等），相对项目根目录
--   ldscript ：可选，指定链接脚本文件名（startup/linker 目录下），
--              缺省时根据 --device 自动选择
--   exclude       ：可选，需要从 SDK bsp 目录排除的源文件（相对 sdk/bsp 的文件名），
--                    如 QEMU 例程排除 syscalls.c 改用 semihost.c
--   extra_defines ：可选，额外编译宏（如 QEMU 目标加 HK32F030M_QEMU）
-- ============================================================================
function sdk_firmware(name, srcdir, ldscript, exclude, extra_defines)
    target(name)
        set_kind("binary")
        set_targetdir(path.join("$(builddir)", "bin", name))
        set_basename(name .. ".elf")
        set_default(true)

        -- 启动文件 + SDK 全部源码 + 第三方库 + 例程源码（同一 target，全量 LTO）
        add_files("startup/startup_hk32f030m.s")
        add_files("sdk/hklib/src/*.c")
        add_files("sdk/cmsis/device/source/system_hk32f030m.c")
        add_files("sdk/bsp/*.c")
        -- 第三方库：mpaland printf / SEGGER RTT / FIFO
        add_files("sdk/third_party/printf/printf.c")
        add_files("sdk/third_party/rtt/SEGGER_RTT.c")
        add_files("sdk/third_party/rtt/SEGGER_RTT_printf.c")
        add_files("sdk/third_party/fifo/fifo.c")
        add_files(path.join(os.projectdir(), srcdir, "*.c"))

        add_includedirs("./sdk/third_party")
        -- 排除指定的 SDK bsp 源文件（如 syscalls.c → semihost.c）
        if exclude then
            for _, f in ipairs(exclude) do
                remove_files(path.join("sdk/bsp", f))
            end
        end

        -- 头文件与宏
        add_includedirs(sdk_incdirs)
        local device = get_config("device") or "HK32F030MF4P6"
        local defines = {}
        table.join2(defines, sdk_defines)
        -- mpaland printf 浮点：auto 时 32KB FLASH 开、16KB 关（省 ~4KB）
        local printf_float = get_config("enable_printf_float") or "auto"
        if printf_float == "auto" then
            printf_float = (sdk_get_flash_kb(device) >= 32) and "y" or "n"
        end
        if printf_float ~= "y" then
            table.insert(defines, "PRINTF_DISABLE_SUPPORT_FLOAT")
            table.insert(defines, "PRINTF_DISABLE_SUPPORT_EXPONENTIAL")
        end
        if extra_defines then
            table.join2(defines, extra_defines)
        end
        add_defines(defines)

        -- 编译参数（O2 优化 + 全量 LTO，所有源文件统一）
        -- -g：保留调试信息，供 after_build 中 objdump -d -S 反汇编时穿插 C 源码行
        add_cflags(sdk_cpu_flags, "-g", "-Os", "-flto", sdk_opt_flags, sdk_warn_flags, {force = true})
        add_cxxflags("-fno-exceptions", "-fno-rtti")
        add_asflags(sdk_cpu_flags, "-Os", "-flto")
        set_languages("c23", "c++23")

        add_cflags("-nostdlib", "-nolibc")

        -- 链接参数（ldscript 参数可覆盖自动选择的链接脚本）
        -- 链接参数（ldscript 参数可覆盖自动选择的链接脚本）
        -- @note 使用工具链 newlib（--specs=nano.specs + nosys.specs，链接 -lc -lm -lgcc）
        local linkfile = ldscript or sdk_get_ldscript(device)
        local ldpath = path.join("startup/linker", linkfile)
        local ldflags = {
            "-Os", "-flto",
            "-T" .. ldpath,
            "-Wl,--gc-sections",
            "-nostartfiles",
            "-nostdlib", "-nolibc",
            "-Wl,-Map=" .. path.join("$(builddir)", "bin", name, name .. ".map"),
            "--specs=nano.specs", "--specs=nosys.specs",
            "-Wl,--start-group", "-lc", "-lm", "-lgcc", "-Wl,--end-group",
            "-Wl,--print-memory-usage",
        }
        add_ldflags(sdk_cpu_flags, ldflags, {force = true})

        -- 生成 bin / hex 固件 + C↔汇编对照反汇编（<name>.lst）
        after_build(function(target)
            local elf = target:targetfile()
            local dir = target:targetdir()
            if not os.isdir(dir) then os.mkdir(dir) end
            if not os.isfile(elf) then
                raise("elf not found: " .. elf .. ", please rebuild")
            end

            -- 并行构建（默认 -j 22）时链接刚结束就立即读取 ELF，
            -- Windows 下偶发文件句柄未释放/杀毒软件锁定导致 objcopy 打开失败，
            -- 这里失败后短暂重试，并捕获 stderr 以便定位真实原因
            local function run_retry(prog, args, opts, max_retries)
                local retries = max_retries or 3
                -- 每个 target 独立的临时文件，避免并行构建时互相覆盖
                -- @note 运行时字符串中 $(builddir) 不会被宏展开，必须用真实路径
                local err_tmp = path.join(os.projectdir(), "build", "afterbuild_" .. name .. "_err.txt")
                for i = 1, retries do
                    local exec_opts = {stderr = err_tmp}
                    if opts and opts.stdout then exec_opts.stdout = opts.stdout end
                    local ok = os.execv(prog, args, exec_opts)
                    if ok then
                        -- 成功时 stderr 重定向也会创建空文件，清理掉
                        if os.isfile(err_tmp) then os.rm(err_tmp) end
                        return true
                    end
                    if os.isfile(err_tmp) then
                        local err = io.readfile(err_tmp) or ""
                        os.rm(err_tmp)
                        print(string.format("  !! %s retry %d/%d failed: %s", prog, i, retries, err))
                    end
                    if i < retries then os.sleep(0.2) end
                end
                return false
            end

            local okbin = run_retry("arm-none-eabi-objcopy", {"-O", "binary", elf, path.join(dir, name .. ".bin")})
            local okhex = run_retry("arm-none-eabi-objcopy", {"-O", "ihex",   elf, path.join(dir, name .. ".hex")})
            if not (okbin and okhex) then
                raise("objcopy failed for target '" .. name .. "' (elf: " .. elf .. "), please retry")
            end
            -- 反汇编：-d 反汇编代码段，-S 穿插 C 源码行，-l 显示源文件名/行号
            -- 阅读 .lst：C 源码行与生成的指令一一对应（LTO 内联后行号可能略有偏移）
            local lst = path.join(dir, name .. ".lst")
            run_retry("arm-none-eabi-objdump", {"-d", "-S", "-l", "--no-show-raw-insn", elf}, {stdout = lst})
        end)

        -- 烧录：xmake run <target>  →  构建后调用 J-Link/PyOCD 烧录
        -- @note 烧录逻辑内联在 on_run 中（沙箱环境才提供完整的 os.execv）
        on_run(function(target)
            -- 确保已构建（xmake run 默认会构建，这里防御性检查）
            if not os.isfile(target:targetfile()) then
                os.exec("xmake " .. name)
            end
            local hex_path = path.join(target:targetdir(), name .. ".hex")
            if not os.isfile(hex_path) then
                raise("hex not found: " .. hex_path .. ", please build first")
            end

            local flasher = get_config("flasher") or "jlink"
            local device = get_config("device") or "HK32F030MF4P6"
            -- @note on_run 是运行时回调，$(projectdir) 不会被宏展开，必须用 os.projectdir()
            local misc_dir = path.join(os.projectdir(), "misc")
            local pack_path = path.join(misc_dir, "HKMicroChip.HK32F030xMxx_DFP.1.0.17.pack")

            -- 查找 JLink.exe（先看 --jlinkexe 选项，再查常见路径）
            local function find_jlink()
                local exe = get_config("jlinkexe")
                if exe and os.isfile(exe) then return exe end
                local candidates = {
                    "C:/Program Files/SEGGER/JLink/JLink.exe",
                    "C:/Program Files (x86)/SEGGER/JLink/JLink.exe",
                }
                for _, c in ipairs(candidates) do
                    if os.isfile(c) then return c end
                end
                return "JLink"  -- 最后回退：期望在 PATH 中
            end

            if flasher == "none" then
                print("flasher disabled (--flasher=none), skip flashing")
                return
            elseif flasher == "jlink" then
                -- 生成 J-Link 命令脚本（hex 路径动态写入）
                local script = path.join(os.projectdir(), "build", "flash_" .. name .. ".jlink")
                if not os.isdir(path.directory(script)) then os.mkdir(path.directory(script)) end
                local hex_esc = hex_path:gsub("/", "\\\\")  -- J-Link 命令脚本使用反斜杠
                io.writefile(script, string.format("erase\nloadfile %s 0 noreset\nr\ng\nexit\n", hex_esc))

                local jlink = find_jlink()
                print(string.format(">> Flashing %s with J-Link (%s)...", name, jlink))
                print(">>   device: " .. device)
                -- 将 J-Link 输出写入临时文件，通过检查输出判断是否成功
                -- （JLink.exe 无硬件时退出码仍为 0，不能只看返回码）
                local jlink_tmp = path.join(os.projectdir(), "build", "jlink_out.txt")
                local ok = os.execv(jlink, {
                    "-device", device,
                    "-if", "swd",
                    "-speed", "4000",
                    "-JLinkScriptFile", path.join(misc_dir, "jlink-script"),
                    "-CommanderScript", script,
                }, { stdout = jlink_tmp, stderr = jlink_tmp })
                local jlink_out = ""
                if os.isfile(jlink_tmp) then
                    jlink_out = io.readfile(jlink_tmp) or ""
                    os.rm(jlink_tmp)
                end
                if not ok or jlink_out:find("FAILED") or jlink_out:find("Cannot connect") then
                    print(jlink_out)
                    raise("J-Link flash failed, please check connection/device type")
                end
            elseif flasher == "pyocd" then
                local pyocd = get_config("pyocdexe") or "pyocd"
                local target = string.lower(device)
                local pack_args = {}
                if os.isfile(pack_path) then
                    pack_args = { "--pack", pack_path }
                end
                -- 先检查是否有 probe 连接（避免 pyocd 长时间等待）
                print(">> Checking debug probe with PyOCD...")
                local probe_tmp = path.join(os.projectdir(), "build", "probe_check.txt")
                os.execv(pyocd, { "list", "--probes" }, { stdout = probe_tmp, stderr = probe_tmp })
                local probe_text = ""
                if os.isfile(probe_tmp) then
                    probe_text = io.readfile(probe_tmp) or ""
                    os.rm(probe_tmp)
                end
                if probe_text:find("No available") then
                    raise("No debug probe found! Please connect J-Link/DAPLink/ST-LINK and retry")
                end
                print(string.format(">> Erasing with PyOCD (%s, target %s)...", pyocd, target))
                local eok = os.execv(pyocd, { "erase", "-c", "-t", target, "-f", "2000000", table.unpack(pack_args) })
                if not eok then
                    raise("PyOCD erase failed, please check connection/device type")
                end
                print(string.format(">> Flashing %s with PyOCD...", name))
                local lok = os.execv(pyocd, { "load", hex_path, "-t", target, "-f", "2000000", table.unpack(pack_args) })
                if not lok then
                    raise("PyOCD flash failed, please check connection/device type")
                end
            else
                raise("unknown flasher: " .. flasher .. " (choose jlink/pyocd/none)")
            end
            print(string.format(">> %s flashed OK", name))
        end)
    target_end()
end

-- ============================================================================
-- 应用模板
-- ============================================================================
sdk_firmware("template", "template", nil, nil, {"UART_PORT_TX_PD1"})

-- ============================================================================
-- 参考例程（对应官方例程 01~26）
-- ============================================================================
sdk_firmware("01_led_blink",      "examples/01_led_blink")
sdk_firmware("02_usart_printf",   "examples/02_usart_printf")
sdk_firmware("03_key_led",        "examples/03_key_led")
sdk_firmware("04_mco_output",     "examples/04_mco_output")
sdk_firmware("05_exti_key",       "examples/05_exti_key")
sdk_firmware("06_systick",        "examples/06_systick")
sdk_firmware("08_usart_queue",    "examples/08_usart_queue")
sdk_firmware("09_usart_led",      "examples/09_usart_led")
sdk_firmware("10_i2c_eeprom",     "examples/10_i2c_eeprom")
sdk_firmware("11_i2c_eeprom_gpio", "examples/11_i2c_eeprom_gpio")
sdk_firmware("12_spi_flash",      "examples/12_spi_flash")
sdk_firmware("13_adc_single",     "examples/13_adc_single")
sdk_firmware("14_adc_multi",      "examples/14_adc_multi")
sdk_firmware("15_tim6_timer",     "examples/15_tim6_timer")
sdk_firmware("16_tim1_timer",     "examples/16_tim1_timer")
sdk_firmware("17_tim1_pwm",       "examples/17_tim1_pwm")
sdk_firmware("18_tim1_capture",   "examples/18_tim1_capture")
sdk_firmware("19_iwdg",           "examples/19_iwdg")
sdk_firmware("20_wwdg",           "examples/20_wwdg")
sdk_firmware("21_pwr_sleep",      "examples/21_pwr_sleep")
sdk_firmware("22_pwr_stop",       "examples/22_pwr_stop")
sdk_firmware("23_pwr_stop_awu",   "examples/23_pwr_stop_awu")
sdk_firmware("24_ram_led", "examples/24_ram_led")
sdk_firmware("25_internal_flash", "examples/25_internal_flash")
sdk_firmware("26_flash_protect",  "examples/26_flash_protect")

-- ============================================================================
-- 移植自 hk32f030m-template-main 的例程（功能不与官方 01~26 重复）
-- ============================================================================
sdk_firmware("27_max7219_led",  "examples/27_max7219_led")   -- SPI 驱动 MAX7219 8x8 点阵
sdk_firmware("28_i2s_audio",    "examples/28_i2s_audio")     -- I2S 音频输出（8kHz 语音）
sdk_firmware("29_adc_polling",  "examples/29_adc_polling")   -- ADC 单次轮询多通道
sdk_firmware("30_internal_eeprom", "examples/30_internal_eeprom") -- 内部 EEPROM 读写 + UID 读取
-- ============================================================================
-- QEMU 验证例程（无硬件环境运行）
--   链接脚本：hk32f030m_qemu.ld（FLASH 0x0 / RAM 0x20000000，microbit 机器）
--   宏 HK32F030M_QEMU：跳过 SystemInit 中 FLASH 信息区读取（QEMU 未映射）
--   输出：microbit 板载 nRF51 UART0（-serial file:xxx 收集）
--   运行：qemu-system-arm -machine microbit -nographic -serial file:uart_out.txt \
--           -kernel build/bin/99_qemu/99_qemu.bin
-- ============================================================================
sdk_firmware("99_qemu", "examples/99_qemu", "hk32f030m_qemu.ld", nil, {"HK32F030M_QEMU"})

sdk_firmware("100_mini_recorder", "examples/100_mini_recorder", "hk32f030m_qemu.ld", nil, {"UART_PORT_TX_PD1"})
-- 101_mini_recorder2：真实硬件（按键=GPIO）。RAM 实测 4KB（网上资料 2KB 有误），
-- 改用 16k_flash_4k_ram 链接脚本（4K SRAM），串口 1Mbps，可用 --enable_adc_test=y 切纯 ADC 测试
sdk_firmware("101_mini_recorder2", "examples/101_mini_recorder2", "hk32f030m_flash_16k_4k.ld", nil,
             {"UART_PORT_TX_PD1", "DEBUG_USART_BAUDRATE=1000000"})

