#!/usr/bin/env python3
"""
Simple OAOS Component Tester
Test individual components without hanging
"""

import os
import sys
import subprocess
from pathlib import Path
import argparse

def test_component(component_name):
    """Test a specific component"""
    project_root = Path(__file__).parent
    
    print(f"🧪 Testing OAOS Component: {component_name}")
    print("=" * 50)
    
    # Find component directory
    if component_name == "system":
        component_dir = project_root / "system"
        print("Testing entire system directory...")
    else:
        component_dir = project_root / "system" / component_name
    
    if not component_dir.exists():
        print(f"❌ Component directory not found: {component_dir}")
        return False
    
    print(f"📁 Component directory: {component_dir}")
    
    # Analyze component structure
    print("\n📊 Component Analysis:")
    
    # Count files
    c_files = list(component_dir.glob("**/*.c"))
    cpp_files = list(component_dir.glob("**/*.cpp"))
    h_files = list(component_dir.glob("**/*.h"))
    cmake_files = list(component_dir.glob("**/CMakeLists.txt"))
    
    print(f"C files:      {len(c_files)}")
    print(f"C++ files:    {len(cpp_files)}")
    print(f"Header files: {len(h_files)}")
    print(f"CMake files:  {len(cmake_files)}")
    
    # Check for main CMakeLists.txt
    main_cmake = component_dir / "CMakeLists.txt"
    if main_cmake.exists():
        print("✓ Has CMakeLists.txt")
        
        # Try to read and validate CMakeLists.txt
        try:
            cmake_content = main_cmake.read_text()
            if "add_" in cmake_content:
                print("✓ CMakeLists.txt contains build targets")
            else:
                print("⚠ CMakeLists.txt may be incomplete")
        except Exception as e:
            print(f"⚠ Error reading CMakeLists.txt: {e}")
    else:
        print("✗ No CMakeLists.txt found")
    
    # Check for README
    readme_files = list(component_dir.glob("README*"))
    if readme_files:
        print(f"✓ Documentation: {readme_files[0].name}")
    else:
        print("✗ No README found")
    
    # List source files
    if len(c_files) + len(cpp_files) > 0:
        print(f"\n📄 Source Files:")
        all_sources = c_files + cpp_files
        for i, source in enumerate(all_sources[:5]):  # Show first 5
            rel_path = source.relative_to(component_dir)
            size_kb = source.stat().st_size // 1024
            print(f"  {rel_path} ({size_kb} KB)")
        
        if len(all_sources) > 5:
            print(f"  ... and {len(all_sources) - 5} more files")
    
    # Test basic cmake configuration (without building)
    if main_cmake.exists():
        print(f"\n🔧 Testing CMake Configuration:")
        build_dir = component_dir / "build"
        
        try:
            # Create build directory
            build_dir.mkdir(exist_ok=True)
            
            # Try cmake configure with dry-run
            print("  Attempting CMake configure...")
            result = subprocess.run(
                ["cmake", "..", "-DCMAKE_BUILD_TYPE=Debug"],
                cwd=build_dir,
                capture_output=True,
                text=True,
                timeout=30  # 30 second timeout
            )
            
            if result.returncode == 0:
                print("✓ CMake configuration successful")
                
                # Check what would be built
                if "Built target" in result.stdout or "Configuring done" in result.stdout:
                    print("✓ Build targets configured")
                
                return True
            else:
                print("✗ CMake configuration failed")
                if result.stderr:
                    # Show first few lines of error
                    error_lines = result.stderr.split('\n')[:3]
                    for line in error_lines:
                        if line.strip():
                            print(f"  Error: {line.strip()}")
                return False
                
        except subprocess.TimeoutExpired:
            print("⏱️ CMake configuration timed out (30s)")
            return False
        except FileNotFoundError:
            print("✗ CMake not found - install cmake first")
            return False
        except Exception as e:
            print(f"✗ Error testing CMake: {e}")
            return False
    
    # If no CMakeLists.txt, still consider it a success if it has source files
    if len(c_files) + len(cpp_files) > 0:
        print(f"\n✓ Component has {len(c_files) + len(cpp_files)} source files")
        return True
    
    print("\n⚠ Component appears to be empty or incomplete")
    return False

def main():
    parser = argparse.ArgumentParser(description="Test OAOS Components")
    parser.add_argument("component", help="Component name to test (e.g., ui_framework, services, system)")
    
    args = parser.parse_args()
    
    try:
        success = test_component(args.component)
        
        if success:
            print(f"\n🎉 Component '{args.component}' test completed successfully!")
        else:
            print(f"\n❌ Component '{args.component}' test failed")
        
        sys.exit(0 if success else 1)
        
    except KeyboardInterrupt:
        print("\n\n⏹️ Test interrupted by user")
        sys.exit(1)
    except Exception as e:
        print(f"\n❌ Error during test: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()