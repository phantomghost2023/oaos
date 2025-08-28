#include "file_browser_screen.h"
#include "oaos/ui_framework.h"
#include "oaos/file_manager.h"
#include <iostream>
#include <algorithm>

namespace oaos {
namespace file_manager {
namespace ui {

class FileBrowserScreen {
public:
    FileBrowserScreen(FileManagerApp* app) : app_(app), window_(nullptr), current_path_("/home/user") {}

    bool initialize() {
        try {
            // Create main window
            window_ = oaos::ui::UIContext::getInstance().createWindow(
                "OAOS File Manager", 1000, 700
            );
            
            if (!window_) {
                std::cerr << "Failed to create file manager window" << std::endl;
                return false;
            }

            setupUI();
            refreshFileList();
            return true;

        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize file browser screen: " << e.what() << std::endl;
            return false;
        }
    }

    void show() {
        if (window_) {
            window_->show();
        }
    }

    void hide() {
        if (window_) {
            window_->hide();
        }
    }

private:
    FileManagerApp* app_;
    oaos::ui::Window* window_;
    std::string current_path_;
    
    // UI elements
    oaos::ui::Label* path_label_;
    oaos::ui::Button* back_button_;
    oaos::ui::Button* forward_button_;
    oaos::ui::Button* up_button_;
    oaos::ui::Button* home_button_;
    oaos::ui::TextField* search_field_;
    oaos::ui::ListView* file_list_;
    oaos::ui::Panel* sidebar_;
    oaos::ui::Panel* preview_panel_;
    oaos::ui::Label* status_label_;

    std::vector<FileInfo> current_files_;
    std::vector<std::string> navigation_history_;
    int history_index_ = -1;

    void setupUI() {
        auto main_layout = window_->createHorizontalLayout();
        
        // Create sidebar
        createSidebar(main_layout);
        
        // Create main content area
        auto content_layout = main_layout->createVerticalLayout();
        content_layout->setWeight(3);
        
        // Create toolbar
        createToolbar(content_layout);
        
        // Create file list area
        auto file_area_layout = content_layout->createHorizontalLayout();
        file_area_layout->setWeight(1);
        
        createFileList(file_area_layout);
        createPreviewPanel(file_area_layout);
        
        // Create status bar
        createStatusBar(content_layout);
    }

    void createSidebar(oaos::ui::Layout* parent) {
        sidebar_ = parent->createPanel();
        sidebar_->setWidth(200);
        sidebar_->setPadding(8);
        
        auto sidebar_layout = sidebar_->createVerticalLayout();
        
        // Bookmarks section
        auto bookmarks_label = sidebar_layout->createLabel("Bookmarks");
        bookmarks_label->setTextWeight(oaos::ui::TextWeight::BOLD);
        bookmarks_label->setMargin(0, 0, 0, 8);
        
        auto bookmarks = app_->getFileSystemManager()->getBookmarks();
        for (const auto& bookmark : bookmarks) {
            auto bookmark_button = sidebar_layout->createButton(getDisplayName(bookmark));
            bookmark_button->setAlignment(oaos::ui::Alignment::LEFT);
            bookmark_button->onClick([this, bookmark]() {
                navigateToPath(bookmark);
            });
        }
        
        // Recent files section
        auto recent_label = sidebar_layout->createLabel("Recent Files");
        recent_label->setTextWeight(oaos::ui::TextWeight::BOLD);
        recent_label->setMargin(16, 0, 0, 8);
        
        auto recent_files = app_->getFileSystemManager()->getRecentFiles();
        for (size_t i = 0; i < std::min(recent_files.size(), size_t(5)); ++i) {
            const auto& file = recent_files[i];
            auto recent_button = sidebar_layout->createButton(getDisplayName(file));
            recent_button->setAlignment(oaos::ui::Alignment::LEFT);
            recent_button->onClick([this, file]() {
                navigateToFile(file);
            });
        }
        
        // Storage info
        auto storage_label = sidebar_layout->createLabel("Storage");
        storage_label->setTextWeight(oaos::ui::TextWeight::BOLD);
        storage_label->setMargin(16, 0, 0, 8);
        
        auto storage_info = app_->getFileSystemManager()->getStorageInfo(current_path_);
        auto storage_text = "Used: " + formatBytes(storage_info.used_space) + "\n" +
                           "Free: " + formatBytes(storage_info.free_space);
        auto storage_display = sidebar_layout->createLabel(storage_text);
        storage_display->setTextSize(12);
    }

    void createToolbar(oaos::ui::Layout* parent) {
        auto toolbar_layout = parent->createHorizontalLayout();
        toolbar_layout->setPadding(8);
        toolbar_layout->setSpacing(4);
        
        // Navigation buttons
        back_button_ = toolbar_layout->createButton("Back");
        back_button_->setIcon("arrow_back");
        back_button_->onClick([this]() { navigateBack(); });
        
        forward_button_ = toolbar_layout->createButton("Forward");
        forward_button_->setIcon("arrow_forward");
        forward_button_->onClick([this]() { navigateForward(); });
        
        up_button_ = toolbar_layout->createButton("Up");
        up_button_->setIcon("arrow_upward");
        up_button_->onClick([this]() { navigateUp(); });
        
        home_button_ = toolbar_layout->createButton("Home");
        home_button_->setIcon("home");
        home_button_->onClick([this]() { navigateToPath("/home/user"); });
        
        // Path display
        path_label_ = toolbar_layout->createLabel(current_path_);
        path_label_->setWeight(1);
        path_label_->setTextSize(14);
        
        // Search field
        search_field_ = toolbar_layout->createTextField();
        search_field_->setPlaceholder("Search files...");
        search_field_->setWidth(200);
        search_field_->onTextChanged([this](const std::string& text) {
            if (!text.empty()) {
                performSearch(text);
            } else {
                refreshFileList();
            }
        });
        
        // Action buttons
        auto new_folder_button = toolbar_layout->createButton("New Folder");
        new_folder_button->setIcon("create_new_folder");
        new_folder_button->onClick([this]() { createNewFolder(); });
        
        auto upload_button = toolbar_layout->createButton("Upload");
        upload_button->setIcon("upload");
        upload_button->onClick([this]() { showUploadDialog(); });
    }

    void createFileList(oaos::ui::Layout* parent) {
        file_list_ = parent->createListView();
        file_list_->setWeight(2);
        
        // Set up columns
        file_list_->addColumn("Name", 300);
        file_list_->addColumn("Size", 100);
        file_list_->addColumn("Type", 100);
        file_list_->addColumn("Modified", 150);
        
        // Set up selection handler
        file_list_->onSelectionChanged([this](int index) {
            if (index >= 0 && index < current_files_.size()) {
                showFilePreview(current_files_[index]);
            }
        });
        
        // Set up double-click handler
        file_list_->onDoubleClick([this](int index) {
            if (index >= 0 && index < current_files_.size()) {
                const auto& file = current_files_[index];
                if (file.is_directory) {
                    navigateToPath(file.path);
                } else {
                    openFile(file);
                }
            }
        });
        
        // Set up context menu
        file_list_->onRightClick([this](int index) {
            if (index >= 0 && index < current_files_.size()) {
                showContextMenu(current_files_[index]);
            }
        });
    }

    void createPreviewPanel(oaos::ui::Layout* parent) {
        preview_panel_ = parent->createPanel();
        preview_panel_->setWidth(300);
        preview_panel_->setPadding(8);
        
        auto preview_layout = preview_panel_->createVerticalLayout();
        
        auto preview_label = preview_layout->createLabel("Preview");
        preview_label->setTextWeight(oaos::ui::TextWeight::BOLD);
        preview_label->setMargin(0, 0, 0, 8);
        
        // Preview content will be added dynamically
    }

    void createStatusBar(oaos::ui::Layout* parent) {
        auto status_layout = parent->createHorizontalLayout();
        status_layout->setPadding(8);
        status_layout->setHeight(30);
        
        status_label_ = status_layout->createLabel("Ready");
        status_label_->setWeight(1);
        status_label_->setTextSize(12);
        
        // File count and selection info
        auto file_count_label = status_layout->createLabel("");
        file_count_label->setTextSize(12);
        updateFileCountLabel(file_count_label);
    }

    void refreshFileList() {
        try {
            current_files_ = app_->getFileSystemManager()->listDirectory(current_path_);
            updateFileListDisplay();
            updateNavigationButtons();
            path_label_->setText(current_path_);
            
            status_label_->setText("Loaded " + std::to_string(current_files_.size()) + " items");
            
        } catch (const std::exception& e) {
            status_label_->setText("Error: " + std::string(e.what()));
        }
    }

    void updateFileListDisplay() {
        file_list_->clear();
        
        for (const auto& file : current_files_) {
            std::vector<std::string> row;
            
            // Name with icon
            std::string name = file.name;
            if (file.is_directory) {
                name = "📁 " + name;
            } else {
                name = getFileIcon(file) + " " + name;
            }
            row.push_back(name);
            
            // Size
            if (file.is_directory) {
                row.push_back("--");
            } else {
                row.push_back(formatBytes(file.size));
            }
            
            // Type
            if (file.is_directory) {
                row.push_back("Folder");
            } else {
                row.push_back(file.mime_type);
            }
            
            // Modified time
            row.push_back(formatTime(file.modified_time));
            
            file_list_->addRow(row);
        }
    }

    void navigateToPath(const std::string& path) {
        // Add current path to history
        if (history_index_ == -1 || navigation_history_[history_index_] != current_path_) {
            // Remove forward history if we're navigating to a new path
            if (history_index_ < navigation_history_.size() - 1) {
                navigation_history_.erase(navigation_history_.begin() + history_index_ + 1, 
                                        navigation_history_.end());
            }
            
            navigation_history_.push_back(current_path_);
            history_index_ = navigation_history_.size() - 1;
        }
        
        current_path_ = path;
        refreshFileList();
    }

    void navigateToFile(const std::string& file_path) {
        std::string parent_path = std::filesystem::path(file_path).parent_path().string();
        navigateToPath(parent_path);
        
        // Select the file in the list
        for (size_t i = 0; i < current_files_.size(); ++i) {
            if (current_files_[i].path == file_path) {
                file_list_->setSelection(i);
                break;
            }
        }
    }

    void navigateBack() {
        if (history_index_ > 0) {
            history_index_--;
            current_path_ = navigation_history_[history_index_];
            refreshFileList();
        }
    }

    void navigateForward() {
        if (history_index_ < navigation_history_.size() - 1) {
            history_index_++;
            current_path_ = navigation_history_[history_index_];
            refreshFileList();
        }
    }

    void navigateUp() {
        std::string parent_path = std::filesystem::path(current_path_).parent_path().string();
        if (parent_path != current_path_) {
            navigateToPath(parent_path);
        }
    }

    void updateNavigationButtons() {
        back_button_->setEnabled(history_index_ > 0);
        forward_button_->setEnabled(history_index_ < navigation_history_.size() - 1);
        up_button_->setEnabled(current_path_ != "/");
    }

    void performSearch(const std::string& query) {
        try {
            auto search_results = app_->getFileSystemManager()->searchFiles(query, current_path_);
            current_files_ = search_results;
            updateFileListDisplay();
            
            status_label_->setText("Found " + std::to_string(search_results.size()) + " results for '" + query + "'");
            
        } catch (const std::exception& e) {
            status_label_->setText("Search error: " + std::string(e.what()));
        }
    }

    void showFilePreview(const FileInfo& file) {
        // Clear previous preview
        preview_panel_->clear();
        
        auto preview_layout = preview_panel_->createVerticalLayout();
        
        // File name
        auto name_label = preview_layout->createLabel(file.name);
        name_label->setTextWeight(oaos::ui::TextWeight::BOLD);
        name_label->setMargin(0, 0, 0, 8);
        
        // File details
        auto details_text = "Size: " + formatBytes(file.size) + "\n" +
                           "Type: " + file.mime_type + "\n" +
                           "Modified: " + formatTime(file.modified_time);
        auto details_label = preview_layout->createLabel(details_text);
        details_label->setTextSize(12);
        details_label->setMargin(0, 0, 0, 8);
        
        // Generate preview if supported
        if (app_->getMediaPreviewManager()) {
            auto preview_info = app_->getMediaPreviewManager()->generatePreview(file.path);
            
            if (!preview_info.thumbnail_path.empty()) {
                auto thumbnail = preview_layout->createImage(preview_info.thumbnail_path);
                thumbnail->setMaxSize(200, 200);
                thumbnail->setMargin(0, 0, 0, 8);
            }
            
            // Show metadata
            if (!preview_info.metadata.empty()) {
                auto metadata_label = preview_layout->createLabel("Metadata:");
                metadata_label->setTextWeight(oaos::ui::TextWeight::BOLD);
                metadata_label->setMargin(0, 0, 0, 4);
                
                for (const auto& [key, value] : preview_info.metadata) {
                    auto metadata_item = preview_layout->createLabel(key + ": " + value);
                    metadata_item->setTextSize(11);
                }
            }
        }
    }

    void openFile(const FileInfo& file) {
        // TODO: Open file with appropriate application
        std::cout << "Opening file: " << file.path << std::endl;
        status_label_->setText("Opening " + file.name + "...");
    }

    void showContextMenu(const FileInfo& file) {
        // TODO: Implement context menu
        std::cout << "Context menu for: " << file.path << std::endl;
    }

    void createNewFolder() {
        // TODO: Show new folder dialog
        std::cout << "Creating new folder..." << std::endl;
    }

    void showUploadDialog() {
        // TODO: Show file upload dialog
        std::cout << "Showing upload dialog..." << std::endl;
    }

    void updateFileCountLabel(oaos::ui::Label* label) {
        int file_count = 0, folder_count = 0;
        for (const auto& file : current_files_) {
            if (file.is_directory) {
                folder_count++;
            } else {
                file_count++;
            }
        }
        
        std::string text = std::to_string(folder_count) + " folders, " + 
                          std::to_string(file_count) + " files";
        label->setText(text);
    }

    std::string getDisplayName(const std::string& path) {
        return std::filesystem::path(path).filename().string();
    }

    std::string getFileIcon(const FileInfo& file) {
        if (file.mime_type.starts_with("image/")) return "🖼️";
        if (file.mime_type.starts_with("video/")) return "🎥";
        if (file.mime_type.starts_with("audio/")) return "🎵";
        if (file.mime_type == "application/pdf") return "📄";
        if (file.mime_type.starts_with("text/")) return "📝";
        return "📄";
    }

    std::string formatBytes(int64_t bytes) {
        const char* units[] = {"B", "KB", "MB", "GB", "TB"};
        int unit = 0;
        double size = bytes;
        
        while (size >= 1024 && unit < 4) {
            size /= 1024;
            unit++;
        }
        
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%.1f %s", size, units[unit]);
        return std::string(buffer);
    }

    std::string formatTime(int64_t timestamp) {
        auto time = std::chrono::system_clock::from_time_t(timestamp);
        auto time_t = std::chrono::system_clock::to_time_t(time);
        auto tm = *std::localtime(&time_t);
        
        char buffer[32];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &tm);
        return std::string(buffer);
    }
};

} // namespace ui
} // namespace file_manager
} // namespace oaos