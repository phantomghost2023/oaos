#include "oaos/sdk.h"
#include <iostream>
#include <string>
#include <vector>

using namespace oaos::sdk;

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options] <project_name> <output_directory>\n";
    std::cout << "\nOptions:\n";
    std::cout << "  --type <type>         Project type: native-cpp, native-rust, flutter, react-native, web-app, system-service\n";
    std::cout << "  --package <name>      Package name (e.g., com.example.app)\n";
    std::cout << "  --author <name>       Author name\n";
    std::cout << "  --description <desc>  Project description\n";
    std::cout << "  --arch <arch>         Target architecture: arm64, arm32, x86_64, x86\n";
    std::cout << "  --template <name>     Use specific template\n";
    std::cout << "  --list-templates      List available templates\n";
    std::cout << "  --help                Show this help message\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << program_name << " --type native-cpp MyApp ./MyApp\n";
    std::cout << "  " << program_name << " --type flutter --author \"John Doe\" MyFlutterApp ./MyFlutterApp\n";
}

ProjectType parseProjectType(const std::string& type_str) {
    if (type_str == "native-cpp") return ProjectType::NATIVE_CPP;
    if (type_str == "native-rust") return ProjectType::NATIVE_RUST;
    if (type_str == "flutter") return ProjectType::FLUTTER;
    if (type_str == "react-native") return ProjectType::REACT_NATIVE;
    if (type_str == "web-app") return ProjectType::WEB_APP;
    if (type_str == "system-service") return ProjectType::SYSTEM_SERVICE;
    
    std::cerr << "Unknown project type: " << type_str << std::endl;
    return ProjectType::NATIVE_CPP; // Default
}

TargetArchitecture parseArchitecture(const std::string& arch_str) {
    if (arch_str == "arm64") return TargetArchitecture::ARM64;
    if (arch_str == "arm32") return TargetArchitecture::ARM32;
    if (arch_str == "x86_64") return TargetArchitecture::X86_64;
    if (arch_str == "x86") return TargetArchitecture::X86;
    
    std::cerr << "Unknown architecture: " << arch_str << std::endl;
    return TargetArchitecture::ARM64; // Default
}

void listTemplates() {
    TemplateManager template_manager;
    
    std::cout << "Available project templates:\n\n";
    
    for (int type = 0; type <= static_cast<int>(ProjectType::SYSTEM_SERVICE); ++type) {
        ProjectType project_type = static_cast<ProjectType>(type);
        std::string type_name;
        
        switch (project_type) {
            case ProjectType::NATIVE_CPP: type_name = "Native C++"; break;
            case ProjectType::NATIVE_RUST: type_name = "Native Rust"; break;
            case ProjectType::FLUTTER: type_name = "Flutter"; break;
            case ProjectType::REACT_NATIVE: type_name = "React Native"; break;
            case ProjectType::WEB_APP: type_name = "Web App"; break;
            case ProjectType::SYSTEM_SERVICE: type_name = "System Service"; break;
        }
        
        std::cout << type_name << ":\n";
        auto templates = template_manager.getAvailableTemplates(project_type);
        
        if (templates.empty()) {
            std::cout << "  (No templates available)\n";
        } else {
            for (const auto& template_name : templates) {
                std::cout << "  - " << template_name << "\n";
            }
        }
        std::cout << "\n";
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    // Parse command line arguments
    ProjectConfig config;
    config.type = ProjectType::NATIVE_CPP;
    config.target_arch = TargetArchitecture::ARM64;
    config.version = "1.0.0";
    
    std::string project_name;
    std::string output_directory;
    std::string template_name;
    bool show_help = false;
    bool list_templates_flag = false;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--type" && i + 1 < argc) {
            config.type = parseProjectType(argv[++i]);
        } else if (arg == "--package" && i + 1 < argc) {
            config.package_name = argv[++i];
        } else if (arg == "--author" && i + 1 < argc) {
            config.author = argv[++i];
        } else if (arg == "--description" && i + 1 < argc) {
            config.description = argv[++i];
        } else if (arg == "--arch" && i + 1 < argc) {
            config.target_arch = parseArchitecture(argv[++i]);
        } else if (arg == "--template" && i + 1 < argc) {
            template_name = argv[++i];
        } else if (arg == "--list-templates") {
            list_templates_flag = true;
        } else if (arg == "--help") {
            show_help = true;
        } else if (arg[0] != '-') {
            if (project_name.empty()) {
                project_name = arg;
            } else if (output_directory.empty()) {
                output_directory = arg;
            }
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    if (show_help) {
        printUsage(argv[0]);
        return 0;
    }
    
    if (list_templates_flag) {
        listTemplates();
        return 0;
    }
    
    if (project_name.empty() || output_directory.empty()) {
        std::cerr << "Project name and output directory are required" << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    // Set project name and generate package name if not provided
    config.name = project_name;
    if (config.package_name.empty()) {
        if (config.author.empty()) {
            config.author = "developer";
        }
        config.package_name = generatePackageName(project_name, config.author);
    }
    
    // Validate package name
    if (!isValidPackageName(config.package_name)) {
        std::cerr << "Invalid package name: " << config.package_name << std::endl;
        std::cerr << "Package name should follow format: com.example.app" << std::endl;
        return 1;
    }
    
    // Initialize SDK
    SDKManager sdk;
    std::string sdk_path = getSDKPath();
    
    if (!sdk.initialize(sdk_path)) {
        std::cerr << "Failed to initialize OAOS SDK" << std::endl;
        std::cerr << "SDK path: " << sdk_path << std::endl;
        return 1;
    }
    
    std::cout << "Creating OAOS project..." << std::endl;
    std::cout << "  Name: " << config.name << std::endl;
    std::cout << "  Package: " << config.package_name << std::endl;
    std::cout << "  Type: ";
    
    switch (config.type) {
        case ProjectType::NATIVE_CPP: std::cout << "Native C++"; break;
        case ProjectType::NATIVE_RUST: std::cout << "Native Rust"; break;
        case ProjectType::FLUTTER: std::cout << "Flutter"; break;
        case ProjectType::REACT_NATIVE: std::cout << "React Native"; break;
        case ProjectType::WEB_APP: std::cout << "Web App"; break;
        case ProjectType::SYSTEM_SERVICE: std::cout << "System Service"; break;
    }
    std::cout << std::endl;
    
    std::cout << "  Architecture: ";
    switch (config.target_arch) {
        case TargetArchitecture::ARM64: std::cout << "ARM64"; break;
        case TargetArchitecture::ARM32: std::cout << "ARM32"; break;
        case TargetArchitecture::X86_64: std::cout << "x86_64"; break;
        case TargetArchitecture::X86: std::cout << "x86"; break;
    }
    std::cout << std::endl;
    
    std::cout << "  Output: " << output_directory << std::endl;
    
    // Create project
    if (template_name.empty()) {
        // Use SDK manager to create project
        if (!sdk.createProject(config, output_directory)) {
            std::cerr << "Failed to create project" << std::endl;
            return 1;
        }
    } else {
        // Use template manager
        TemplateManager template_manager;
        if (!template_manager.createFromTemplate(template_name, config, output_directory)) {
            std::cerr << "Failed to create project from template: " << template_name << std::endl;
            return 1;
        }
    }
    
    std::cout << "\nProject created successfully!" << std::endl;
    std::cout << "\nNext steps:" << std::endl;
    std::cout << "  1. cd " << output_directory << std::endl;
    std::cout << "  2. oaos-build --config debug" << std::endl;
    std::cout << "  3. oaos-emulator --start" << std::endl;
    
    sdk.shutdown();
    return 0;
}