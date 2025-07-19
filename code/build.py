#!/usr/bin/env python3
"""
DropLang 项目自动化构建与运行脚本 - 支持多编译器版
-------------------------------------
功能：
1. 支持 MSVC/GCC/Clang/MinGW 等多种编译器
2. 自动检测编译器并配置合适的生成器
3. 支持多种构建配置（Debug/Release）
4. 智能查找编译器路径
5. 跨平台构建支持
"""

import os
import sys
import platform
import argparse
import subprocess
import shutil
import time
import shlex
from pathlib import Path

def parse_arguments():
    """解析命令行参数"""
    parser = argparse.ArgumentParser(description='DropLang 项目自动化构建系统')
    
    # 构建配置参数
    parser.add_argument('-c', '--config', 
                        choices=['Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel'],
                        default='Debug',
                        help='构建配置 (默认: Debug)')
    
    # 编译器选择
    parser.add_argument('--compiler',
                        choices=['auto', 'MSVC', 'GCC', 'Clang', 'MinGW'],
                        default='auto',
                        help='选择编译器 (默认: auto)')
    
    # 构建系统选择
    parser.add_argument('--build-system',
                        choices=['auto', 'Make', 'Ninja', 'Visual Studio'],
                        default='auto',
                        help='选择构建系统 (默认: auto)')
    
    # 目标架构 (主要用于MSVC)
    parser.add_argument('--arch',
                        choices=['x64', 'Win32', 'ARM', 'ARM64'],
                        default='x64',
                        help='目标架构 (默认: x64)')
    
    # 输出目录
    parser.add_argument('--output-dir',
                        default='build',
                        help='构建输出目录 (默认: build)')
    
    # 目标名称
    parser.add_argument('--target-name',
                        default='droplang',
                        help='可执行文件名 (不带扩展名)')
    
    # 操作选项
    parser.add_argument('--clean', action='store_true',
                        help='清理构建目录')
    parser.add_argument('--run', action='store_true',
                        help='构建后运行程序')
    parser.add_argument('--run-args', default='',
                        help='传递给程序的参数')
    parser.add_argument('--verbose', action='store_true',
                        help='显示详细输出')
    parser.add_argument('--static', action='store_true',
                        help='使用静态链接')
    parser.add_argument('--vs-version', default='17',
                        help='Visual Studio版本 (默认: 17)')
    
    return parser.parse_args()

def get_project_root():
    """获取脚本所在位置作为项目根目录"""
    return Path(__file__).resolve().parent

def find_msvc_tools(version='17', arch='x64', verbose=False):
    """查找MSVC编译器和构建工具"""
    # 尝试使用vswhere查找Visual Studio安装路径
    program_files = os.environ.get('ProgramFiles(x86)') or os.environ.get('ProgramFiles')
    vswhere_path = Path(program_files) / 'Microsoft Visual Studio' / 'Installer' / 'vswhere.exe'
    
    if vswhere_path.exists():
        cmd = [
            str(vswhere_path),
            '-version', f'[{version}.0,{int(version)+1}.0)',
            '-products', '*',
            '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64',
            '-property', 'installationPath',
            '-latest'
        ]
        
        if verbose:
            print(f"🔍 查找VS {version} 路径: {' '.join(cmd)}")
            
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode == 0 and result.stdout.strip():
            vs_path = Path(result.stdout.strip())
            vcvars_path = vs_path / 'VC' / 'Auxiliary' / 'Build' / 'vcvarsall.bat'
            
            if vcvars_path.exists():
                if verbose:
                    print(f"✅ 找到VC工具: {vcvars_path}")
                return str(vcvars_path), f"Visual Studio {version} {int(version) + 2005}"
    
    # 回退到标准路径
    known_paths = [
        f"C:/Program Files/Microsoft Visual Studio/{version}/Community/VC/Auxiliary/Build/vcvarsall.bat",
        f"C:/Program Files (x86)/Microsoft Visual Studio/{version}/Community/VC/Auxiliary/Build/vcvarsall.bat",
        "C:/Program Files (x86)/Microsoft Visual Studio/2019/Community/VC/Auxiliary/Build/vcvarsall.bat",
        "C:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Auxiliary/Build/vcvarsall.bat",
    ]
    
    for path in known_paths:
        if Path(path).exists():
            if verbose:
                print(f"✅ 找到VC工具: {path}")
            return path, f"Visual Studio {version} {int(version) + 2015}"
    
    if verbose:
        print("⚠️ 未找到vcvarsall.bat，请确保已安装Visual Studio")
    return None, None

def find_compiler(compiler_type, verbose=False):
    """查找指定编译器的路径"""
    # 自动检测编译器
    if compiler_type == 'auto':
        if platform.system() == "Windows":
            # 在Windows上优先查找MSVC
            vcvars, _ = find_msvc_tools(verbose=verbose)
            if vcvars:
                return "MSVC", None, None
            
            # 然后查找MinGW
            mingw_path = find_in_paths("gcc.exe", [
                "C:/msys64/mingw64/bin",
                "C:/msys64/ucrt64/bin",
                "C:/MinGW/bin",
                "C:/Program Files/mingw-w64/mingw64/bin",
            ], verbose)
            if mingw_path:
                return "MinGW", mingw_path, "MinGW Makefiles"
            
            # 最后查找其他编译器
            for c_type in ["GCC", "Clang"]:
                compiler_path = find_in_paths(f"{c_type.lower()}.exe", [], verbose)
                if compiler_path:
                    return c_type, compiler_path, "Ninja" if c_type == "Clang" else "MinGW Makefiles"
        else:
            # 在Linux/macOS上优先使用GCC
            compiler_path = shutil.which("gcc")
            if compiler_path:
                return "GCC", compiler_path, "Unix Makefiles"
            
            # 然后尝试Clang
            compiler_path = shutil.which("clang")
            if compiler_path:
                return "Clang", compiler_path, "Ninja"
    
    # 特定编译器查找
    if compiler_type == 'MSVC':
        vcvars, generator = find_msvc_tools(verbose=verbose)
        return "MSVC", vcvars, generator
    
    elif compiler_type == 'MinGW':
        search_paths = [
            "C:/msys64/mingw64/bin",
            "C:/msys64/ucrt64/bin",
            "C:/MinGW/bin",
            "C:/Program Files/mingw-w64/mingw64/bin",
        ]
        compiler_path = find_in_paths("gcc.exe", search_paths, verbose)
        return "MinGW", compiler_path, "MinGW Makefiles"
    
    elif compiler_type == 'GCC':
        if platform.system() == "Windows":
            compiler_path = find_in_paths("gcc.exe", [], verbose)
            return "GCC", compiler_path, "MinGW Makefiles"
        return "GCC", shutil.which("gcc"), "Unix Makefiles"
    
    elif compiler_type == 'Clang':
        if platform.system() == "Windows":
            compiler_path = find_in_paths("clang.exe", [], verbose)
            return "Clang", compiler_path, "Ninja"
        return "Clang", shutil.which("clang"), "Ninja"
    
    return None, None, None

def find_in_paths(filename, additional_paths, verbose=False):
    """在指定路径列表中查找文件"""
    paths = list(additional_paths)
    paths.extend(os.environ.get('PATH', '').split(os.pathsep))
    
    if verbose:
        print(f"🔍 在以下路径查找 {filename}:")
        for p in paths:
            print(f"  - {p}")
    
    for path_str in paths:
        path = Path(path_str)
        if not path.exists() or not path.is_dir():
            continue
            
        for file in path.glob(f"*{filename}*"):
            if file.is_file():
                if verbose:
                    print(f"✅ 在 {path} 找到: {file}")
                return file
    
    # 在环境变量PATH中查找
    compiler_path = shutil.which(filename)
    if compiler_path:
        compiler_path = Path(compiler_path)
        if verbose:
            print(f"✅ 在PATH中找到: {compiler_path}")
        return compiler_path
    
    if verbose:
        print(f"⚠️ 未找到 {filename}")
    return None

def run_command(command, cwd, shell=False, verbose=False):
    """运行命令并捕获输出 - 修复编码问题"""
    if verbose:
        print(f"🚀 执行命令: {' '.join([str(c) for c in command])}")
        print(f"📂 工作目录: {cwd}")
        if shell:
            print("💻 使用Shell模式")
    
    start_time = time.time()

    try:
        process = subprocess.run(
            command,
            cwd=str(cwd),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=False, # 获取字节流而非字符串
            shell=shell
        )
    except Exception as e:
        if verbose:
            print(f"❌ 命令执行失败: {str(e)}")
        return False
    
    duration = time.time() - start_time
    
    if verbose or process.returncode != 0:
        if process.returncode == 0:
            print(f"✅ 命令成功完成 ({duration:.2f}秒)")
        else:
            print(f"❌ 命令失败 ({duration:.2f}秒)")
        
        # 手动尝试多种可能的解码方式
        byte_output = process.stdout
        for encoding in ['gbk', 'utf-8']:
            try:
                output = byte_output.decode(encoding)
                break
            except UnicodeDecodeError:
                continue
        else:
            output = byte_output.decode(errors='replace')  # 作为最后手段

        if output:
            print("\n命令输出:")
            print("-" * 50)
            print(output)
            print("-" * 50)
    
    return process.returncode == 0

def clean_build(output_dir, verbose=False):
    """清理构建目录"""
    output_path = Path(output_dir)
    if verbose:
        print(f"🧹 正在清理构建目录: {output_path}")
    
    if output_path.exists() and output_path.is_dir():
        try:
            shutil.rmtree(output_path)
            if verbose:
                print(f"✅ 成功清理目录")
            return True
        except Exception as e:
            print(f"❌ 清理目录失败: {str(e)}")
            return False
    else:
        if verbose:
            print("⚠️ 构建目录不存在，无需清理")
        return True

def configure_cmake(project_root, build_dir, config, compiler_type, 
                    compiler_path, generator, arch, static_build, 
                    vs_version, verbose=False):
    """配置CMake项目"""
    cmake_args = [
        "cmake",
        "-S", str(project_root),
        "-B", str(build_dir),
    ]
    
    # 添加构建配置
    if compiler_type == "MSVC":
        cmake_args.extend(["-A", arch])
    else:
        cmake_args.append(f"-DCMAKE_BUILD_TYPE={config}")
    
    # 设置构建系统
    if generator:
        cmake_args.extend(["-G", generator])
    elif compiler_type == "MSVC":
        cmake_args.extend(["-G", f"Visual Studio {vs_version} {int(vs_version)+2005}"])
    
    # 设置编译器
    if compiler_type != "MSVC" and compiler_path:
        cmake_args.append(f"-DCMAKE_C_COMPILER={compiler_path}")
    
    # 设置静态链接
    if static_build:
        if compiler_type == "MSVC":
            cmake_args.append("-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded")
        else:
            cmake_args.append("-DCMAKE_EXE_LINKER_FLAGS=-static")
    
    if verbose:
        print("⚙️  CMake配置参数:")
        print("   " + " ".join(cmake_args))
    
    success = run_command(cmake_args, project_root, verbose=verbose)
    return success

def build_project(build_dir, config, compiler_type, verbose=False):
    """构建项目"""
    if compiler_type == "MSVC":
        # MSVC使用cmake --build命令
        build_cmd = [
            "cmake",
            "--build", ".",
            "--config", config,
            "--parallel", "4"
        ]
    else:
        if platform.system() == "Windows":
            build_cmd = ["cmake", "--build", ".", "--config", config]
        else:
            build_cmd = ["make", "-j4"]
    
    if verbose:
        print("🔨 构建命令:")
        print("   " + " ".join(build_cmd))
    
    return run_command(build_cmd, build_dir, verbose=verbose)

def find_executable(build_dir, target_name, config, compiler_type, verbose=False):
    """查找可执行文件"""
    build_path = Path(build_dir)
    
    # 常见可执行文件路径
    search_paths = []
    
    if compiler_type == "MSVC":
        search_paths.append(build_path / config / f"{target_name}.exe")
        search_paths.append(build_path / "bin" / config / f"{target_name}.exe")
    else:
        search_paths.append(build_path / "output" / f"{target_name}.exe")
        search_paths.append(build_path / "output" / f"{target_name}")
    
    if verbose:
        print(f"🔍 在以下位置查找可执行文件:")
        for path in search_paths:
            print(f"  - {path}")
    
    for path in search_paths:
        if path.exists():
            if verbose:
                print(f"✅ 找到可执行文件: {path}")
            return path
    
    # 使用递归查找作为后备方案
    if verbose:
        print("⚠️ 常见位置未找到，递归搜索构建目录...")
    
    for root, _, files in os.walk(build_dir):
        for file in files:
            if file == target_name or file == target_name + '.exe':
                path = Path(root) / file
                if verbose:
                    print(f"✅ 找到可执行文件: {path}")
                return path
    
    if verbose:
        print("❌ 未找到可执行文件")
    return None

def run_executable(executable_path, run_args, verbose=False):
    """运行可执行文件"""
    if not executable_path or not executable_path.exists():
        print(f"❌ 无法找到可执行文件: {executable_path}")
        return False
    
    # 解析运行参数
    args_list = []
    if run_args:
        args_list = shlex.split(run_args)
    
    command = [str(executable_path)] + args_list
    
    # 获取可执行文件所在目录
    cwd = executable_path.parent
    
    if verbose:
        print(f"🏃 运行程序: {' '.join(command)}")
        print(f"📂 工作目录: {cwd}\n")
        print("-" * 50)
    else:
        print("\n"+"-" * 50)
    
    start_time = time.time()

    try:
        process = subprocess.run(
            command,
            cwd=str(cwd),
            stdout=sys.stdout,
            stderr=sys.stderr,
            text=True
        )
    except Exception as e:
        print(f"❌ 运行程序失败: {str(e)}")
        return False

    duration = time.time() - start_time

    print("-" * 50 + "\n")
    print(f"🛑 程序执行完毕")
    print(f"🔢 返回代码: {process.returncode}")
    print(f"⏳ 总共耗时: {duration:.2f}秒")
    
    return True

def setup_msvc_environment(vcvars_path, arch, verbose=False):
    """设置MSVC环境变量"""
    if not vcvars_path or not Path(vcvars_path).exists():
        return False
    
    # 映射用户输入的架构参数到 vcvarsall.bat 的参数
    if arch == "x64":
        arch_param = "x64"
    elif arch == "Win32":
        arch_param = "x86"  # Win32 使用 x86 参数
    elif arch == "ARM":
        arch_param = "arm"
    elif arch == "ARM64":
        arch_param = "arm64"
    else:
        arch_param = "x86"  # 默认为 Win32
    
    # 使用vsvarsall.bat设置环境
    cmd = f'"{vcvars_path}" {arch_param} && set'

    if verbose:
        print(f"⚙️  设置MSVC环境: {cmd}")

    try:
        result = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            encoding='utf-8',
            errors='replace',
            shell=True
        )
    except Exception as e:
        if verbose:
            print(f"❌ 设置MSVC环境失败: {str(e)}")
        return False
    
    if result.returncode != 0:
        if verbose:
            print(f"❌ vcvarsall.bat执行失败: {result.stderr}")
        return False
    
    # 解析环境变量
    for line in result.stdout.split('\n'):
        if '=' in line:
            key, value = line.split('=', 1)
            os.environ[key] = value.strip()
    
    if verbose:
        print("✅ MSVC环境设置成功")
    
    return True

def main():
    # 解析命令行参数
    args = parse_arguments()

    # 查找编译器
    if args.verbose:
        print(f"🔧 查找编译器: {args.compiler}...")

    compiler_type, compiler_path, generator = find_compiler(args.compiler, args.verbose)

    if not compiler_type:
        print(f"❌ 找不到合适的编译器")
        return

    if compiler_type == "MSVC":
        # 设置MSVC环境
        if compiler_path:
            if not setup_msvc_environment(compiler_path, args.arch, args.verbose):
                print("❌ 无法设置MSVC环境")
                return

    print(f"🛠️  使用编译器: {compiler_type}")
    if compiler_path:
        print(f"   - 路径: {compiler_path}")
    if generator:
        print(f"   - 生成器: {generator}")

        # 获取项目根目录
    project_root = get_project_root()
    print(f"📁 项目根目录: {project_root}")
    
    # 处理构建目录
    build_dir = project_root / args.output_dir / compiler_type
    build_dir = build_dir.resolve()
    
    # 清理模式
    if args.clean:
        if clean_build(build_dir, args.verbose):
            print("🧹 清理完成")
        else:
            print("⚠️ 清理过程中出现问题")
        return
    
    # 创建构建目录
    try:
        build_dir.mkdir(parents=True, exist_ok=True)
        print(f"📂 构建目录: {build_dir}")
    except Exception as e:
        print(f"❌ 创建构建目录失败: {str(e)}")
        return
    
    # 配置CMake
    print(f"⚙️  配置 {args.config} 构建...")
    success = configure_cmake(
        project_root=project_root,
        build_dir=build_dir,
        config=args.config,
        compiler_type=compiler_type,
        compiler_path=compiler_path,
        generator=generator,
        arch=args.arch,
        static_build=args.static,
        vs_version=args.vs_version,
        verbose=args.verbose
    )
    
    if not success:
        print("❌ CMake配置失败")
        return
    
    # 构建项目
    print(f"🔨 正在构建 {args.config} 版本...")
    success = build_project(
        build_dir=build_dir,
        config=args.config,
        compiler_type=compiler_type,
        verbose=args.verbose
    )
    
    if not success:
        print("❌ 项目构建失败")
        return
    
    print(f"✅ {args.target_name} 构建成功")
    
    # 如果指定了运行选项
    if args.run:
        # 查找可执行文件
        if args.verbose:
            print(f"🔍 查找可执行文件: {args.target_name}")
        
        executable_path = find_executable(
            build_dir=build_dir,
            target_name=args.target_name,
            config=args.config,
            compiler_type=compiler_type,
            verbose=args.verbose
        )
        
        if executable_path and executable_path.exists():
            print(f"🚀 运行程序: {executable_path}")
            if args.run_args:
                print(f"📌 运行参数: {args.run_args}")
            run_executable(executable_path, args.run_args, args.verbose)
        else:
            print(f"❌ 找不到可执行文件: {args.target_name}")
            print(f"请检查构建目录内容: {build_dir}")

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\n🛑 操作被用户取消")
        sys.exit(1)
    except Exception as e:
        print(f"\n❌ 发生未预期错误: {str(e)}")
        import traceback
        traceback.print_exc()
        sys.exit(1)