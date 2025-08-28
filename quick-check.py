#!/usr/bin/env python3
"""
Quick OAOS Health Check
Fast verification of project completeness without building
"""

import os
import sys
from pathlib import Path
import argparse

def quick_check(component_name=None):
    """Quick health check of OAOS components"""
    project_root = Path(__file__).parent
    
    if component_name:
        print(f"🔍 Quick Check: {component_name}")
    else:
        print("🔍 Quick Check: Full OAOS Project")
    print("=" * 50)
    
    if component_name and component_name != "all":
        # Check specific component
        if component_name == "system":
            component_dir = project_root / "system"
        else:
            component_dir = project_root / "system" / component_name
        
        if not component_dir.exists():
            print(f"❌ Component not found: {component_name}")
            return False
        
        return check_component(component_dir, component_name)
    else:
        # Check all components
        system_dir = project_root / "system"
        if not system_dir.exists():
            print("❌ System directory not found")
            return False
        
        print("📊 Component Health Check:")
        total_score = 0
        component_count = 0
        
        for item in sorted(system_dir.iterdir()):
            if item.is_dir() and item.name != "include":
                component_count += 1
                score = check_component(item, item.name, brief=True)
                total_score += score
        
        print(f"\n🎯 Overall Health: {total_score}/{component_count * 100:.0f}%")
        
        if total_score > component_count * 80:
            print("🎉 OAOS project is in excellent health!")
            return True
        elif total_score > component_count * 60:
            print("✅ OAOS project is in good health")
            return True
        else:
            print("⚠️ OAOS project needs attention")
            return False

def check_component(component_dir, name, brief=False):
    """Check a single component and return health score (0-100)"""
    score = 0
    
    if not brief:
        print(f"\n📁 {name}")
        print("-" * 30)
    
    # Check for source files (40 points)
    c_files = list(component_dir.glob("**/*.c"))
    cpp_files = list(component_dir.glob("**/*.cpp"))
    h_files = list(component_dir.glob("**/*.h"))
    
    source_count = len(c_files) + len(cpp_files)
    if source_count > 0:
        score += 40
        if not brief:
            print(f"✓ Source files: {source_count} ({len(c_files)} C, {len(cpp_files)} C++)")
    else:
        if not brief:
            print("✗ No source files found")
    
    # Check for headers (20 points)
    if len(h_files) > 0:
        score += 20
        if not brief:
            print(f"✓ Header files: {len(h_files)}")
    else:
        if not brief:
            print("✗ No header files found")
    
    # Check for CMakeLists.txt (20 points)
    cmake_file = component_dir / "CMakeLists.txt"
    if cmake_file.exists():
        score += 20
        if not brief:
            print("✓ Has CMakeLists.txt")
        
        # Bonus: Check if CMakeLists.txt looks complete (10 points)
        try:
            cmake_content = cmake_file.read_text()
            if any(keyword in cmake_content for keyword in ["add_library", "add_executable", "target_"]):
                score += 10
                if not brief:
                    print("✓ CMakeLists.txt has build targets")
        except:
            pass
    else:
        if not brief:
            print("✗ No CMakeLists.txt")
    
    # Check for documentation (10 points)
    readme_files = list(component_dir.glob("README*"))
    if readme_files:
        score += 10
        if not brief:
            print(f"✓ Documentation: {readme_files[0].name}")
    else:
        if not brief:
            print("✗ No documentation")
    
    if brief:
        status = "🟢" if score >= 80 else "🟡" if score >= 60 else "🔴"
        print(f"  {status} {name:20} - {score}% ({source_count} sources)")
    else:
        print(f"\n📊 Component Score: {score}/100")
        if score >= 80:
            print("🎉 Excellent component!")
        elif score >= 60:
            print("✅ Good component")
        else:
            print("⚠️ Component needs work")
    
    return score

def main():
    parser = argparse.ArgumentParser(description="Quick OAOS Health Check")
    parser.add_argument("component", nargs="?", default="all", 
                       help="Component to check (default: all)")
    
    args = parser.parse_args()
    
    try:
        success = quick_check(args.component)
        
        print(f"\n{'='*50}")
        if success:
            print("✅ Health check completed successfully!")
            print("\n🚀 Ready for development!")
            print("💡 Try: python quick-check.py <component_name> for detailed analysis")
        else:
            print("⚠️ Health check found issues")
            print("💡 Check individual components for details")
        
        sys.exit(0 if success else 1)
        
    except KeyboardInterrupt:
        print("\n\n⏹️ Check interrupted by user")
        sys.exit(1)
    except Exception as e:
        print(f"\n❌ Error during check: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()