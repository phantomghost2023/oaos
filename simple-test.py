#!/usr/bin/env python3
"""
Simple OAOS Project Analyzer
Quick analysis of the Open Android OS project structure and components
"""

import os
import sys
from pathlib import Path

def analyze_oaos():
    """Analyze the OAOS project structure"""
    project_root = Path(__file__).parent
    
    print("🚀 Open Android OS Project Analysis")
    print("=" * 50)
    
    # Check main directories
    main_dirs = ["system", "tools", "testing", "kernel", "docs"]
    
    print("\n📁 Project Structure:")
    for dir_name in main_dirs:
        dir_path = project_root / dir_name
        if dir_path.exists():
            file_count = len([f for f in dir_path.rglob("*") if f.is_file()])
            print(f"✓ {dir_name:12} - {file_count} files")
        else:
            print(f"✗ {dir_name:12} - Missing")
    
    # Count source files
    print("\n📄 Source Code Analysis:")
    c_files = list(project_root.glob("**/*.c"))
    cpp_files = list(project_root.glob("**/*.cpp"))
    h_files = list(project_root.glob("**/*.h"))
    py_files = list(project_root.glob("**/*.py"))
    cmake_files = list(project_root.glob("**/CMakeLists.txt"))
    
    print(f"C files:        {len(c_files)}")
    print(f"C++ files:      {len(cpp_files)}")
    print(f"Header files:   {len(h_files)}")
    print(f"Python files:   {len(py_files)}")
    print(f"CMake files:    {len(cmake_files)}")
    
    # Analyze system components
    system_dir = project_root / "system"
    if system_dir.exists():
        print("\n🛠️ System Components:")
        for item in system_dir.iterdir():
            if item.is_dir():
                source_files = len(list(item.glob("**/*.c")) + list(item.glob("**/*.cpp")))
                has_cmake = (item / "CMakeLists.txt").exists()
                cmake_status = "✓" if has_cmake else "✗"
                print(f"  {item.name:20} - {source_files:3} sources {cmake_status} CMake")
    
    # Check for key files
    print("\n📋 Key Project Files:")
    key_files = ["README.md", "CMakeLists.txt", "LICENSE", "PROJECT_STATUS.md"]
    for file_name in key_files:
        file_path = project_root / file_name
        if file_path.exists():
            size_kb = file_path.stat().st_size // 1024
            print(f"✓ {file_name:20} - {size_kb} KB")
        else:
            print(f"✗ {file_name:20} - Missing")
    
    # Test basic functionality
    print("\n🧪 Basic Tests:")
    
    # Test 1: Check if main CMakeLists.txt is valid
    main_cmake = project_root / "CMakeLists.txt"
    if main_cmake.exists():
        try:
            content = main_cmake.read_text()
            if "project(" in content and "cmake_minimum_required" in content:
                print("✓ Main CMakeLists.txt looks valid")
            else:
                print("⚠ Main CMakeLists.txt may be incomplete")
        except:
            print("✗ Error reading main CMakeLists.txt")
    
    # Test 2: Check system services
    services_dir = project_root / "system" / "services"
    if services_dir.exists():
        service_files = list(services_dir.glob("*.c"))
        print(f"✓ Found {len(service_files)} system services")
        for service in service_files[:3]:  # Show first 3
            print(f"  - {service.name}")
        if len(service_files) > 3:
            print(f"  ... and {len(service_files) - 3} more")
    
    # Test 3: Check UI framework
    ui_dir = project_root / "system" / "ui_framework"
    if ui_dir.exists():
        ui_sources = list(ui_dir.glob("**/*.cpp"))
        print(f"✓ UI Framework has {len(ui_sources)} C++ files")
    
    print("\n🎯 Summary:")
    total_sources = len(c_files) + len(cpp_files)
    print(f"Total source files: {total_sources}")
    print(f"Build system files: {len(cmake_files)}")
    
    if total_sources > 100 and len(cmake_files) > 20:
        print("🎉 OAOS appears to be a complete, well-structured project!")
        print("\n📋 Next Steps:")
        print("1. Install build tools (cmake, gcc/clang)")
        print("2. Try building individual components")
        print("3. Run integration tests")
        return True
    else:
        print("⚠️  Project may be incomplete or missing components")
        return False

if __name__ == "__main__":
    try:
        success = analyze_oaos()
        sys.exit(0 if success else 1)
    except KeyboardInterrupt:
        print("\n\n⏹️  Analysis interrupted by user")
        sys.exit(1)
    except Exception as e:
        print(f"\n❌ Error during analysis: {e}")
        sys.exit(1)