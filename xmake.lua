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
--   xmake                            构建全部目标（app + template + 44 个例程 = 46 个固件目标：
--                                    官方 01~30、31_sigma_delta_dac、33~42
--                                    原厂功能移植例程、99_qemu、100/101_mini_recorder）
--   xmake <target>                   构建单个目标（如 xmake 01_led_blink）
--   产物：build/<mode>/bin/<target>/<target>.elf|.bin|.hex|.lst|.map
--
-- 注：通用 BSP（bsp_delay/bsp_usart/bsp_debug/bsp_led/bsp_key/bsp_exti）集中在
--     sdk/bsp/，由 sdk_firmware 扫描例程源码的 #include "bsp_xxx.h" 自动引入，
--     例程目录只保留各自的专有 BSP（bsp_adc/bsp_tim/…）；SDK 通用层（启动文件/
--     固件库/CMSIS/系统调用适配/第三方库）由 sdk object 目标编译一次后由各固件目标
--     add_deps 链接。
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
-- 选项：烧录器（jlink / jlink-bin / pyocd / none）
--   用法：xmake f --flasher=jlink      烧 <name>.hex（自带地址，推荐）
--         xmake f --flasher=jlink-bin  烧裸 <name>.bin（显式 0x08000000 基地址）
--         xmake f --flasher=pyocd      用 PyOCD 烧 hex
--         xmake f --flasher=none       只构建不烧录
--   说明：jlink 与 jlink-bin 烧写的固件内容完全相同，区别仅在传输格式；
--         bin 无地址信息，需从链接脚本解析基地址，故额外做容量越界校验
-- ============================================================================
option("flasher")
    set_default("jlink")
    set_showmenu(true)
    set_values("jlink", "jlink-bin", "pyocd", "none")
    set_description("Programmer: jlink (hex) / jlink-bin (raw bin) / pyocd / none")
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
-- @note 通用 BSP（bsp_delay/bsp_usart/bsp_debug/bsp_led/bsp_key/bsp_exti）统一放在
--       sdk/bsp/，由 sdk_firmware 按例程源码中的 #include "bsp_xxx.h" 自动引入；
--       例程目录只保留各例程特有的 BSP（bsp_adc/bsp_i2c/bsp_tim…）
sdk_incdirs = {
    path.join("$(projectdir)/sdk/include"),
    path.join("$(projectdir)/sdk/cmsis/core"),
    path.join("$(projectdir)/sdk/cmsis/device/include"),
    path.join("$(projectdir)/sdk/hklib/inc"),
    -- 通用 BSP（例程通过 #include "bsp_xxx.h" 使用，源码由 sdk_firmware 自动加入）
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
-- 计算公共编译宏：器件宏 + mpaland printf 浮点裁剪 + 额外宏
--   extra_defines ：可选，额外编译宏（如 QEMU 目标加 HK32F030M_QEMU）
-- ============================================================================
function sdk_calc_defines(extra_defines)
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
    return defines
end

-- ============================================================================
-- 通用 BSP 引入表
--   通用 BSP 源码集中在 sdk/bsp/（bsp_delay/bsp_usart/bsp_debug/bsp_led/bsp_key/
--   bsp_exti），例程目录不再保存这些文件的副本。下表列出每个固件目标需要引入的
--   通用 BSP 模块（由各例程源码中的 #include "bsp_xxx.h" 静态扫描生成，含
--   bsp_debug→bsp_usart 依赖闭包），sdk_firmware 按表把对应 sdk/bsp/*.c 加入
--   该 target 的编译，因此例程本身不需要任何逐个 target 的配置，也不会引入
--   未使用的模块。修改例程 include 后，用 tools/gen_example_bsp.py 重新生成
--   下表；特殊目标可在 sdk_firmware 的 opts.bsp 中显式覆盖。
--   需要把某个例程单独拷出使用时，用 tools/export_example.py 导出（自动带上
--   所需的 BSP 副本，形成自包含目录）。
-- ============================================================================
sdk_bsp_modules = { "bsp_delay", "bsp_usart", "bsp_debug", "bsp_led", "bsp_key", "bsp_exti" }

-- 模块间依赖闭包：例程只写 #include "bsp_debug.h" 时还需要 bsp_usart.c
sdk_bsp_deps = {
    bsp_debug = { "bsp_usart" },
}

-- >>> BSP_USAGE_BEGIN
sdk_bsp_usage = {
    ["app"]                    = { "bsp_delay" },
    ["template"]               = { "bsp_delay" },
    ["01_led_blink"]           = { "bsp_delay", "bsp_led" },
    ["02_usart_printf"]        = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["03_key_led"]             = { "bsp_delay", "bsp_key", "bsp_led" },
    ["04_mco_output"]          = { "bsp_delay" },
    ["05_exti_key"]            = { "bsp_delay", "bsp_exti", "bsp_led" },
    ["06_systick"]             = { "bsp_led" },
    ["08_usart_queue"]         = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["09_usart_led"]           = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["100_mini_recorder"]      = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["101_mini_recorder2"]     = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["10_i2c_eeprom"]          = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["11_i2c_eeprom_gpio"]     = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["12_spi_flash"]           = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["13_adc_single"]          = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["14_adc_multi"]           = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["15_tim6_timer"]          = { "bsp_delay", "bsp_led" },
    ["16_tim1_timer"]          = { "bsp_delay", "bsp_led" },
    ["17_tim1_pwm"]            = { "bsp_delay", "bsp_led" },
    ["18_tim1_capture"]        = { "bsp_delay", "bsp_led" },
    ["19_iwdg"]                = { "bsp_delay", "bsp_key", "bsp_led" },
    ["20_wwdg"]                = { "bsp_delay", "bsp_key", "bsp_led" },
    ["21_pwr_sleep"]           = { "bsp_debug", "bsp_delay", "bsp_exti", "bsp_led", "bsp_usart" },
    ["22_pwr_stop"]            = { "bsp_debug", "bsp_delay", "bsp_exti", "bsp_led", "bsp_usart" },
    ["23_pwr_stop_awu"]        = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["24_ram_led"]             = { "bsp_delay", "bsp_led" },
    ["25_internal_flash"]      = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["26_flash_protect"]       = { "bsp_debug", "bsp_delay", "bsp_key", "bsp_led", "bsp_usart" },
    ["27_max7219_led"]         = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["28_i2s_audio"]           = { "bsp_delay" },
    ["29_adc_polling"]         = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["30_internal_eeprom"]     = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["31_sigma_delta_dac"]     = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["33_reset_test"]          = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["34_clock_test"]          = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["35_pmu_power_test"]      = { "bsp_debug", "bsp_usart" },
    ["36_flash_program_test"]  = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["37_eeprom_program_test"] = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["38_uid_64bit"]           = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["39_beep"]                = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["40_iap_boot"]            = { "bsp_delay", "bsp_usart" },
    ["41_iap_app"]             = { "bsp_debug", "bsp_delay", "bsp_led", "bsp_usart" },
    ["42_i2c_slave"]           = { "bsp_debug", "bsp_delay", "bsp_usart" },
    ["99_qemu"]                = { "bsp_delay", "bsp_led" },
}
-- <<< BSP_USAGE_END

-- 查询某 target 需要的通用 BSP 模块
function sdk_get_bsp(name)
    return sdk_bsp_usage[name] or {}
end

-- ============================================================================
-- 全局编译参数（作用于所有 target：sdk/sdk_qemu object + 全部固件目标）
--   统一 CPU 架构、优化、LTO、警告、语言标准、头文件路径与基础宏，
--   各 target 无需再重复设置；仅 target 专属的额外宏（如 HK32F030M_QEMU、
--   UART_PORT_TX_PD1）在各 target 内单独 add_defines
-- ============================================================================
-- 语言标准
set_languages("c23", "c++23")

-- 头文件搜索路径（全部 target 共用）
add_includedirs(sdk_incdirs)
add_includedirs("./sdk/third_party")

-- 基础编译宏：器件宏 + mpaland printf 浮点裁剪（auto 按 FLASH 容量）
add_defines(sdk_calc_defines())

-- C 编译参数：CPU 架构 + 优化 + 全量 LTO + 告警
--   -g：保留调试信息，供 after_build 中 objdump -d -S 反汇编时穿插 C 源码行
--   force：强制使用（-nostdlib/-nolibc 与 LTO 等不被 xmake 过滤）
add_cflags(sdk_cpu_flags, "-g", "-Os", "-flto", sdk_opt_flags, sdk_warn_flags, "-nostdlib", "-nolibc", {force = true})
-- C++ 编译参数
add_cxxflags("-fno-exceptions", "-fno-rtti")
-- 汇编编译参数
add_asflags(sdk_cpu_flags, "-Os", "-flto")

-- ============================================================================
-- SDK object 目标：SDK 通用层源码（启动文件 + 固件库 + CMSIS + newlib 系统调用适配 + 第三方库）
--   以 object（.o 文件）方式编译，而不是打包成 .a 静态库：
--   - .o 中保留 -flto 的 GIMPLE 中间表示，链接阶段仍可做全程序 LTO 优化
--   - 各固件目标通过 add_deps 依赖本目标，链接时自动加入这些对象文件
--   - SDK 源码只需编译一次，不再每个固件目标重复编译
--   @note 通用 BSP（bsp_delay/bsp_usart/bsp_debug/bsp_led/bsp_key/bsp_exti）集中在
--         sdk/bsp/，由 sdk_firmware 按例程的 #include "bsp_xxx.h" 自动加入该 target
--         的编译，不在此处编译；各例程特有的 BSP 仍随例程目录编译
--   编译参数/头文件路径/基础宏由全局作用域统一设置
--   name         ：目标名
--   extra_defines：可选，额外编译宏（如 QEMU 专用副本加 HK32F030M_QEMU）
-- ============================================================================
function sdk_object_target(name, extra_defines)
    target(name)
        set_kind("object")

        -- 启动文件 + SDK 通用层源码 + 第三方库
        add_files("startup/startup_hk32f030m.s")
        add_files("sdk/hklib/src/*.c")
        add_files("sdk/cmsis/device/source/system_hk32f030m.c")
        -- newlib 系统调用适配（sdk/port，_write 弱引用 bsp_uart_putc，无 BSP 依赖）
        add_files("sdk/port/*.c")
        -- 第三方库：mpaland printf / SEGGER RTT / FIFO
        add_files("sdk/third_party/printf/printf.c")
        add_files("sdk/third_party/rtt/SEGGER_RTT.c")
        add_files("sdk/third_party/rtt/SEGGER_RTT_printf.c")
        add_files("sdk/third_party/fifo/fifo.c")

        -- 额外编译宏（基础宏已全局设置）
        if extra_defines then
            add_defines(extra_defines)
        end
    target_end()
end

-- 普通 SDK object（真实硬件目标使用）
sdk_object_target("sdk")
-- QEMU 专用 SDK object：跳过 SystemInit 中 FLASH 信息区校准读取（QEMU 未映射）
sdk_object_target("sdk_qemu", {"HK32F030M_QEMU"})


-- ============================================================================
-- 创建固件目标（可执行 ELF + bin + hex）
--   编译例程自身的源码及其专有 BSP（main.c + 例程目录内特有 bsp_*.c）；
--   通用 BSP（sdk/bsp）按例程源码的 include 自动引入，例程目录不保存这些副本，
--   需要单独拷贝例程时用 tools/export_example.py 导出为自包含目录。
--   SDK 通用层（固件库/CMSIS/系统调用适配/第三方库）由 sdk/sdk_qemu object 目标
--   编译一次，通过 add_deps 依赖并自动链接其对象文件（保留 LTO 中间表示，
--   链接阶段仍可做全量跨文件 LTO 优化）
--   name          ：目标名
--   srcdir        ：应用源码目录（含 main.c 等），相对项目根目录
--   ldscript      ：可选，指定链接脚本文件名（startup/linker 目录下），
--                   缺省时根据 --device 自动选择
--   extra_defines ：可选，额外编译宏（仅作用于例程自身源码，如 UART_PORT_TX_PD1）
--   sdkdep        ：可选，所依赖的 SDK object 目标名，缺省 "sdk"；
--                   QEMU 例程传 "sdk_qemu"（带 HK32F030M_QEMU 宏）
--   opts          ：可选表，附加编译内容：
--                   opts.files  = { "xxx.c", ... } 额外源码
--                   opts.incdirs = { "path", ... } 额外头文件搜索路径
--   编译参数/头文件路径/基础宏由全局作用域统一设置
-- ============================================================================
function sdk_firmware(name, srcdir, ldscript, extra_defines, sdkdep, opts)
    target(name)
        set_kind("binary")
        set_targetdir(path.join("$(builddir)", "bin", name))
        set_basename(name .. ".elf")
        set_default(true)

        -- 依赖 SDK object 目标（自动链接其对象文件，保留 LTO）
        add_deps(sdkdep or "sdk")

        -- 例程源码
        add_files(path.join(os.projectdir(), srcdir, "*.c"))

        -- 例程目录加入头文件搜索路径（main.h 等）
        add_includedirs(path.join(os.projectdir(), srcdir))

        -- 通用 BSP：按 sdk_bsp_usage 表（opts.bsp 可覆盖）引入 sdk/bsp 下对应源码
        -- （只引入用到的模块，未使用的模块不会进入该固件，避免增大体积）
        local bsp_modules = (opts and opts.bsp) or sdk_get_bsp(name)
        for _, mod in ipairs(bsp_modules) do
            add_files(path.join(os.projectdir(), "sdk", "bsp", mod .. ".c"))
        end

        -- 可选附加源码 / 头文件路径
        if opts then
            if opts.files then
                add_files(opts.files)
            end
            if opts.incdirs then
                add_includedirs(opts.incdirs)
            end
            if opts.cflags then
                add_cflags(opts.cflags)
            end
            if opts.ldflags then
                add_ldflags(opts.ldflags, {force = true})
            end
        end

        -- 额外编译宏（基础宏已全局设置）
        if extra_defines then
            add_defines(extra_defines)
        end

        -- 链接参数（ldscript 参数可覆盖自动选择的链接脚本）
        -- @note 使用工具链 newlib（--specs=nano.specs + nosys.specs，链接 -lc -lm -lgcc）
        local device = get_config("device") or "HK32F030MF4P6"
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

            -- 工具函数：从链接脚本解析 FLASH 起始地址与容量（供裸 bin 寻址/越界校验）
            -- @note 链接脚本中 FLASH 行形如：
            --       FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 16K
            local function parse_flash_region(ld)
                local ld_path = path.join(os.projectdir(), "startup", "linker", ld)
                if os.isfile(ld_path) then
                    local content = io.readfile(ld_path) or ""
                    local origin, size_k = content:match(
                        "FLASH%s*%(%s*%a+%s*%)%s*:%s*ORIGIN%s*=%s*(0x%x+)%s*,%s*LENGTH%s*=%s*(%d+)%s*K")
                    if origin then
                        return tonumber(origin), tonumber(size_k) * 1024
                    end
                end
                -- 解析失败时回退到按器件推断（A 系列 32K，其余 16K）
                return 0x08000000, sdk_get_flash_kb(device) * 1024
            end

            if flasher == "none" then
                print("flasher disabled (--flasher=none), skip flashing")
                return
            elseif flasher == "jlink" or flasher == "jlink-bin" then
                -- jlink-bin：烧裸 bin；否则烧自带地址信息的 hex
                -- @note 转绝对路径写入脚本，使生成的 .jlink 脱离 cwd 也能独立复用
                local use_bin = (flasher == "jlink-bin")
                local fw_path = path.absolute(use_bin
                    and path.join(target:targetdir(), name .. ".bin") or hex_path)
                if not os.isfile(fw_path) then
                    raise("firmware not found: " .. fw_path .. ", please build first")
                end

                -- 生成 J-Link 命令脚本（固件路径动态写入）
                -- @note J-Link 命令脚本路径用反斜杠，并用引号包裹以兼容含空格的路径
                local fw_esc = fw_path:gsub("/", "\\")
                local load_cmd
                if use_bin then
                    -- .bin 是裸二进制、不含地址信息，必须显式给出 FLASH 基地址
                    local base_addr, flash_size = parse_flash_region(linkfile)
                    local bin_size = os.filesize(fw_path)
                    if bin_size <= 0 then
                        raise("bin is empty: " .. fw_path)
                    end
                    if bin_size > flash_size then
                        raise(string.format("bin too large: %d bytes > FLASH %d bytes (script %s)",
                            bin_size, flash_size, linkfile))
                    end
                    print(string.format(">>   bin: %d bytes @ 0x%08X (FLASH %d bytes, script %s)",
                        bin_size, base_addr, flash_size, linkfile))
                    load_cmd = string.format('loadbin "%s", 0x%08X', fw_esc, base_addr)
                else
                    -- loadfile 用于 hex/ihex：文件自带地址，附加 0 = 不附加偏移，noreset = 不自动复位
                    load_cmd = string.format('loadfile "%s" 0 noreset', fw_esc)
                end
                local script = path.join(os.projectdir(), "build", "flash_" .. name .. ".jlink")
                if not os.isdir(path.directory(script)) then os.mkdir(path.directory(script)) end
                io.writefile(script, string.format("erase\n%s\nr\ng\nexit\n", load_cmd))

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
                local eok = os.execv(pyocd, { "erase", "-c", "-t", target, "-f", "1000000", table.unpack(pack_args) })
                if not eok then
                    raise("PyOCD erase failed, please check connection/device type")
                end
                print(string.format(">> Flashing %s with PyOCD...", name))
                local lok = os.execv(pyocd, { "load", hex_path, "-t", target, "-f", "1000000", table.unpack(pack_args) })
                if not lok then
                    raise("PyOCD flash failed, please check connection/device type")
                end
            else
                raise("unknown flasher: " .. flasher .. " (choose jlink/jlink-bin/pyocd/none)")
            end
            print(string.format(">> %s flashed OK", name))
        end)
    target_end()
end

-- ============================================================================
-- 应用入口（app/main.c：最小启动示例，无例程级 BSP；通用 BSP 按 include 自动引入）
-- ============================================================================
sdk_firmware("app", "app")

-- ============================================================================
-- 应用模板
-- ============================================================================
sdk_firmware("template", "template", nil, {"UART_PORT_TX_PD1"})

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
-- 31_sigma_delta_dac：Σ-Δ DAC（ADC 8kHz 采样 → 1bit 调制 → 互补 PWM 输出，同时演示 SPI Flash 读写）
-- A/B 两版 SDK 中仅 HK32F030M_SDK 保留该例程（专有 BSP：bsp_sd_dac/bsp_spi_flash；通用 BSP 自动引入）
sdk_firmware("31_sigma_delta_dac", "examples/31_sigma_delta_dac")

-- 33_reset_test：复位源测试（软件复位/上电复位/IWDG/WWDG/低功耗复位，见 NOTES.md）
sdk_firmware("33_reset_test", "examples/33_reset_test")

-- 42_i2c_slave：I2C 从机（7 位地址 0x58，PC5=SDA/PC6=SCL，中断状态机收发，见 NOTES.md）
sdk_firmware("42_i2c_slave", "examples/42_i2c_slave")

-- 36~39：原厂应用笔记移植（FLASH/E2 裸编程、64 位 UID、BEEP）
sdk_firmware("36_flash_program_test", "examples/36_flash_program_test")
sdk_firmware("37_eeprom_program_test", "examples/37_eeprom_program_test")
sdk_firmware("38_uid_64bit", "examples/38_uid_64bit")
sdk_firmware("39_beep", "examples/39_beep")

-- 34_clock_test / 35_pmu_power_test：时钟与低功耗测试（原厂 2 Clock Test / 3 PMU 移植）
sdk_firmware("34_clock_test", "examples/34_clock_test")
sdk_firmware("35_pmu_power_test", "examples/35_pmu_power_test")

-- 40_iap_boot / 41_iap_app：IAP 双区升级（boot 4KB@0x08000000 + app 12KB@0x08001000）
--   链接脚本见 startup/linker/hk32f030m_iap_boot.ld、hk32f030m_iap_app.ld
--   屏蔽 CMSIS core 中 __set_MSP 的 "sp clobber deprecated" LTO 链接告警（SDK 固有写法）
sdk_firmware("40_iap_boot", "examples/40_iap_boot", "hk32f030m_iap_boot.ld", nil, nil,
             {ldflags = {"-Wno-deprecated"}})
sdk_firmware("41_iap_app", "examples/41_iap_app", "hk32f030m_iap_app.ld", nil, nil,
             {ldflags = {"-Wno-deprecated"}})

-- ============================================================================
-- QEMU 验证例程（无硬件环境运行）
--   链接脚本：hk32f030m_qemu.ld（FLASH 0x0 / RAM 0x20000000，microbit 机器）
--   宏 HK32F030M_QEMU：跳过 SystemInit 中 FLASH 信息区读取（QEMU 未映射）
--   输出：microbit 板载 nRF51 UART0（-serial file:xxx 收集）
--   运行：qemu-system-arm -machine microbit -nographic -serial file:uart_out.txt \
--           -kernel build/bin/99_qemu/99_qemu.bin
-- ============================================================================
sdk_firmware("99_qemu", "examples/99_qemu", "hk32f030m_qemu.ld", nil, "sdk_qemu")

sdk_firmware("100_mini_recorder", "examples/100_mini_recorder", "hk32f030m_qemu.ld", {"UART_PORT_TX_PD1"})
-- 101_mini_recorder2：真实硬件（按键=GPIO）。RAM 实测 4KB（网上资料 2KB 有误），
-- 改用 16k_flash_4k_ram 链接脚本（4K SRAM），串口 1Mbps，可用 --enable_adc_test=y 切纯 ADC 测试
sdk_firmware("101_mini_recorder2", "examples/101_mini_recorder2", "hk32f030m_flash_16k_4k.ld",
             {"UART_PORT_TX_PD1", "DEBUG_USART_BAUDRATE=1000000"})

