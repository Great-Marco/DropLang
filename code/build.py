#!/usr/bin/env python3
"""
DropLang 项目自动化构建与运行脚本 - 修正版
-------------------------------------
功能：
1. 自动检测脚本所在位置为项目根目录
2. 支持 Debug/Release 构建配置
3. 支持多种编译器选择（MinGW/GCC/Clang）
4. 支持多种构建系统（Make/Ninja）
5. 自动创建构建目录结构
6. 可选运行构建结果
7. 支持清理构建目录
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
                        choices=['Debug', 'Release'],
                        default='Debug',
                        help='构建配置 (Debug/Release)')
    
    # 编译器选择
    parser.add_argument('--compiler',
                        choices=['MinGW', 'GCC', 'Clang'],
                        default='MinGW',
                        help='选择编译器')
    
    # 构建系统选择
    parser.add_argument('--build-system',
                        choices=['Make', 'Ninja'],
                        default='Make',
                        help='选择构建系统')
    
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
    
    return parser.parse_args()

def get_project_root():
    """获取脚本所在位置作为项目根目录"""
    return Path(__file__).resolve().parent

def find_compiler(compiler_type, verbose=False):
    """查找指定编译器的路径"""
    if compiler_type == 'MinGW':
        # 在Windows上优先查找MinGW
        search_paths = [
            "C:/msys64/mingw64/bin",
            "C:/msys64/ucrt64/bin",
            "C:/MinGW/bin",
            "C:/Program Files/mingw-w64/mingw64/bin",
        ]
        
        # 在PATH环境变量中查找
        paths = os.environ.get('PATH', '').split(os.pathsep)
        paths = [Path(p) for p in paths if Path(p).is_dir()]
        
        return find_in_paths("gcc.exe", search_paths + paths, verbose)
    
    elif compiler_type == 'GCC':
        if platform.system() == "Windows":
            return find_in_paths("gcc.exe", [], verbose)
        return "gcc"
    
    elif compiler_type == 'Clang':
        if platform.system() == "Windows":
            return find_in_paths("clang.exe", [], verbose)
        return "clang"
    
    return None

def find_in_paths(filename, paths, verbose=False):
    """在指定路径列表中查找文件"""
    for path in paths:
        path = Path(path)
        if not path.is_dir():
            continue
            
        for file in path.glob(f"*{filename}*"):
            if file.is_file():
                if verbose:
                    print(f"🔍 在 {path} 找到编译器: {file}")
                return file
    
    # 在环境变量PATH中查找
    compiler_path = shutil.which(filename)
    if compiler_path:
        compiler_path = Path(compiler_path)
        if verbose:
            print(f"🔍 在环境变量PATH中找到编译器: {compiler_path}")
        return compiler_path
    
    if verbose:
        print(f"⚠️ 未找到 {filename}，请确保正确安装并添加到PATH环境变量")
    
    return None

def run_command(command, cwd, verbose=False):
    """运行命令并捕获输出"""
    if verbose:
        print(f"🚀 执行命令: {' '.join([str(c) for c in command])}")
        print(f"📂 工作目录: {cwd}")
    
    start_time = time.time()
    
    # 重定向输出
    stdout_output = subprocess.PIPE
    stderr_output = subprocess.STDOUT
    
    process = subprocess.run(
        command,
        cwd=str(cwd),
        stdout=stdout_output,
        stderr=stderr_output,
        text=True
    )
    
    duration = time.time() - start_time
    
    if verbose:
        if process.returncode == 0:
            print(f"✅ 命令成功完成 ({duration:.2f}秒)")
        else:
            print(f"❌ 命令失败 ({duration:.2f}秒)")
        
        if process.stdout:
            print("\n命令输出:")
            print("-" * 50)
            print(process.stdout)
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
                print(f"✓ 成功清理目录")
            return True
        except Exception as e:
            print(f"❌ 清理目录失败: {str(e)}")
            return False
    else:
        if verbose:
            print("⚠️ 构建目录不存在，无需清理")
        return True

def configure_cmake(project_root, build_dir, config, compiler_path, 
                   build_system, target_name, static_build, verbose=False):
    """配置CMake项目"""
    cmake_args = [
        "cmake",
        "-S", str(project_root),
        "-B", str(build_dir),
        f"-DCMAKE_BUILD_TYPE={config}",
        f"-DDROP_TARGET_NAME={target_name}",
    ]
    
    # 设置构建系统
    if build_system == 'Ninja':
        cmake_args.append("-G")
        cmake_args.append("Ninja")
    else:
        if platform.system() == "Windows":
            cmake_args.append("-G")
            cmake_args.append("MinGW Makefiles")
    
    # 设置编译器
    if compiler_path:
        cmake_args.append(f"-DCMAKE_C_COMPILER={compiler_path}")
    
    # 设置静态链接
    if static_build:
        cmake_args.append("-DCMAKE_EXE_LINKER_FLAGS=-static")
    
    success = run_command(cmake_args, project_root, verbose)
    return success

def build_project(build_dir, build_system, verbose=False):
    """构建项目"""
    if build_system == 'Make':
        # Windows上使用mingw32-make
        if platform.system() == "Windows":
            build_cmd = ["mingw32-make"]
        else:
            build_cmd = ["make"]
        
        # 添加并行选项
        # if os.cpu_count():
        #     build_cmd.extend(["-j", str(os.cpu_count())])
        build_cmd.extend(["-j4"])

    else:  # Ninja
        build_cmd = ["ninja"]

    return run_command(build_cmd, build_dir, verbose)

def find_executable(build_dir, target_name, verbose=False):
    """查找可执行文件"""
    build_path = Path(build_dir)
    
    # 常见可执行文件路径
    search_paths = [
        build_path / 'output'/ (target_name + '.exe'),
        build_path / 'output'/ target_name
    ]
    
    if verbose:
        print(f"🔍 在以下位置查找可执行文件:")
        for path in search_paths:
            print(f"  - {path}")
    
    for path in search_paths:
        if path.exists():
            if verbose:
                print(f"✓ 找到可执行文件: {path}")
            return path
    
    # 使用递归查找作为后备方案
    if verbose:
        print("⚠️ 常见位置未找到，递归搜索构建目录...")
    
    for root, _, files in os.walk(build_dir):
        for file in files:
            if file == target_name or file == target_name + '.exe':
                path = Path(root) / file
                if verbose:
                    print(f"✓ 找到可执行文件: {path}")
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
        # 使用shlex.split可以正确处理带空格的参数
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

    # 运行程序
    process = subprocess.run(
        command,
        cwd=str(cwd),
        stdout=sys.stdout,
        stderr=sys.stderr,
        text=True
    )

    duration = time.time() - start_time

    print("-" * 50 + "\n")
    print(f"🛑 程序执行完毕")
    print(f"🔢 返回代码: {process.returncode}")
    print(f"⏳ 总共耗时:{duration:.2f}秒")
    
    return True

def main():
    # 解析命令行参数
    args = parse_arguments()
    
    # 获取项目根目录
    project_root = get_project_root()
    print(f"📁 项目根目录: {project_root}")
    
    # 处理构建目录
    build_dir = project_root / args.output_dir
    build_dir = build_dir.resolve()
    
    # 清理模式
    if args.clean:
        if clean_build(build_dir, args.verbose):
            print("🧽 清理完成")
        else:
            print("⚠️ 清理过程中出现问题")
        return
    
    # 查找编译器
    if args.verbose:
        print(f"🔧 查找 {args.compiler} 编译器...")
    # compiler_path = find_compiler(args.compiler, args.verbose)
    compiler_path = "gcc"
    
    if not compiler_path:
        print(f"❌ 找不到 {args.compiler} 编译器，请确保已安装并添加到PATH")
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
        compiler_path=str(compiler_path),
        build_system=args.build_system,
        target_name=args.target_name,
        static_build=args.static,
        verbose=args.verbose
    )
    
    if not success:
        print("❌ CMake 配置失败")
        return
    
    # 构建项目
    print(f"🔨 正在构建 {args.config} 版本...")
    success = build_project(build_dir, args.build_system, args.verbose)
    
    if not success:
        print("❌ 项目构建失败")
        return
    
    print(f"✅ {args.target_name} 构建成功")
    
    # 如果指定了运行选项
    if args.run:
        # 查找可执行文件
        if args.verbose:
            print(f"🔍 查找可执行文件: {args.target_name}")
        executable_path = find_executable(build_dir, args.target_name, args.verbose)
        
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