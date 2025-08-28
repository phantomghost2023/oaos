#!/usr/bin/env python3
"""
OAOS Development Suite
Master launcher for all OAOS development and customization tools
"""

import tkinter as tk
from tkinter import ttk, messagebox
import subprocess
import sys
from pathlib import Path

class OAOSDevelopmentSuite:
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("OAOS Development Suite")
        self.root.geometry("800x600")
        self.root.configure(bg='#1a1a1a')
        
        # Available tools
        self.tools = {
            "ui_simulator": {
                "name": "🎮 UI Test Simulator",
                "description": "Interactive OAOS interface simulator",
                "script": "ui_test_simulator.py",
                "category": "Testing"
            },
            "theme_designer": {
                "name": "🎨 Theme Designer",
                "description": "Customize OAOS themes and layouts",
                "script": "tools/oaos-theme-designer.py",
                "category": "Customization"
            },
            "service_builder": {
                "name": "🔧 Service Builder",
                "description": "Create and extend OAOS system services",
                "script": "tools/oaos-service-builder.py",
                "category": "Development"
            },
            "performance_optimizer": {
                "name": "⚡ Performance Optimizer",
                "description": "Optimize OAOS for different hardware",
                "script": "tools/oaos-performance-optimizer.py",
                "category": "Optimization"
            },
            "security_center": {
                "name": "🔒 Security Center",
                "description": "Advanced security and privacy controls",
                "script": "tools/oaos-security-center.py",
                "category": "Security"
            },
            "app_builder": {
                "name": "📱 App Builder",
                "description": "Build native OAOS applications",
                "script": "tools/oaos-app-builder.py",
                "category": "Development"
            },
            "system_dashboard": {
                "name": "📊 System Dashboard",
                "description": "Real-time system monitoring",
                "script": "tools/system_dashboard.py",
                "category": "Monitoring"
            },
            "service_manager": {
                "name": "🚀 Service Manager",
                "description": "Manage OAOS services",
                "script": "run-oaos-simulation.py",
                "category": "Management"
            },
            "master_control": {
                "name": "🎛️ Master Control",
                "description": "Complete system orchestration",
                "script": "oaos-master-control.py",
                "category": "Management"
            },
            "component_tester": {
                "name": "🧪 Component Tester",
                "description": "Test priority components",
                "script": "test-priority-components.py",
                "category": "Testing"
            }
        }
        
        self.setup_ui()
        
    def setup_ui(self):
        # Main container
        main_frame = tk.Frame(self.root, bg='#1a1a1a')
        main_frame.pack(fill=tk.BOTH, expand=True, padx=20, pady=20)
        
        # Title
        title_label = tk.Label(main_frame, text="🚀 OAOS Development Suite", 
                              font=('Arial', 20, 'bold'), fg='#ffffff', bg='#1a1a1a')
        title_label.pack(pady=(0, 10))
        
        subtitle_label = tk.Label(main_frame, text="Complete toolkit for OAOS development and customization", 
                                 font=('Arial', 12), fg='#cccccc', bg='#1a1a1a')
        subtitle_label.pack(pady=(0, 30))
        
        # Create notebook for categories
        self.notebook = ttk.Notebook(main_frame)
        self.notebook.pack(fill=tk.BOTH, expand=True)
        
        # Group tools by category
        categories = {}
        for tool_key, tool_info in self.tools.items():
            category = tool_info["category"]
            if category not in categories:
                categories[category] = []
            categories[category].append((tool_key, tool_info))
        
        # Create tabs for each category
        for category, tools in categories.items():
            self.create_category_tab(category, tools)
        
        # Status bar
        self.status_bar = tk.Label(main_frame, text="Ready - Select a tool to get started", 
                                  font=('Arial', 10), fg='#888888', bg='#1a1a1a', anchor='w')
        self.status_bar.pack(fill=tk.X, pady=(20, 0))
        
    def create_category_tab(self, category, tools):
        """Create a tab for a tool category"""
        frame = ttk.Frame(self.notebook)
        self.notebook.add(frame, text=f"{self.get_category_icon(category)} {category}")
        
        # Category description
        desc_text = self.get_category_description(category)
        desc_label = tk.Label(frame, text=desc_text, font=('Arial', 10), 
                             wraplength=700, justify=tk.LEFT)
        desc_label.pack(pady=(10, 20))
        
        # Tools grid
        tools_frame = tk.Frame(frame)
        tools_frame.pack(fill=tk.BOTH, expand=True, padx=20)
        
        for i, (tool_key, tool_info) in enumerate(tools):
            self.create_tool_card(tools_frame, tool_key, tool_info, i)
            
    def create_tool_card(self, parent, tool_key, tool_info, index):
        """Create a card for a tool"""
        row = index // 2
        col = index % 2
        
        # Card frame
        card_frame = tk.Frame(parent, relief=tk.RAISED, borderwidth=2, bg='#2a2a2a')
        card_frame.grid(row=row, column=col, padx=10, pady=10, sticky='nsew')
        
        # Configure grid weights
        parent.columnconfigure(col, weight=1)
        parent.rowconfigure(row, weight=1)
        
        # Tool name
        name_label = tk.Label(card_frame, text=tool_info["name"], 
                             font=('Arial', 14, 'bold'), fg='#ffffff', bg='#2a2a2a')
        name_label.pack(pady=(15, 5))
        
        # Tool description
        desc_label = tk.Label(card_frame, text=tool_info["description"], 
                             font=('Arial', 10), fg='#cccccc', bg='#2a2a2a',
                             wraplength=300, justify=tk.CENTER)
        desc_label.pack(pady=(0, 15))
        
        # Launch button
        launch_button = tk.Button(card_frame, text="Launch", 
                                 command=lambda: self.launch_tool(tool_key),
                                 font=('Arial', 12, 'bold'), 
                                 bg='#4CAF50', fg='white',
                                 activebackground='#45a049',
                                 relief=tk.FLAT, padx=20, pady=5)
        launch_button.pack(pady=(0, 15))
        
        # Status indicator
        status_label = tk.Label(card_frame, text="● Ready", 
                               font=('Arial', 9), fg='#4CAF50', bg='#2a2a2a')
        status_label.pack(pady=(0, 10))
        
    def get_category_icon(self, category):
        """Get icon for category"""
        icons = {
            "Development": "💻",
            "Testing": "🧪",
            "Customization": "🎨",
            "Optimization": "⚡",
            "Security": "🔒",
            "Monitoring": "📊",
            "Management": "🎛️"
        }
        return icons.get(category, "🔧")
        
    def get_category_description(self, category):
        """Get description for category"""
        descriptions = {
            "Development": "Tools for building and extending OAOS components, services, and applications.",
            "Testing": "Comprehensive testing tools for validating OAOS functionality and performance.",
            "Customization": "Personalize your OAOS experience with themes, layouts, and UI modifications.",
            "Optimization": "Performance tuning and optimization tools for different hardware configurations.",
            "Security": "Advanced security controls, privacy management, and system protection tools.",
            "Monitoring": "Real-time system monitoring, diagnostics, and health tracking tools.",
            "Management": "System administration, service management, and orchestration tools."
        }
        return descriptions.get(category, "OAOS development tools.")
        
    def launch_tool(self, tool_key):
        """Launch a specific tool"""
        tool_info = self.tools[tool_key]
        script_path = Path(tool_info["script"])
        
        if not script_path.exists():
            messagebox.showerror("Error", f"Tool script not found: {script_path}")
            return
            
        try:
            self.status_bar.config(text=f"Launching {tool_info['name']}...")
            self.root.update()
            
            # Launch the tool
            subprocess.Popen([sys.executable, str(script_path)])
            
            self.status_bar.config(text=f"✅ {tool_info['name']} launched successfully")
            
        except Exception as e:
            messagebox.showerror("Error", f"Failed to launch {tool_info['name']}: {e}")
            self.status_bar.config(text=f"❌ Failed to launch {tool_info['name']}")
            
    def run(self):
        # Add welcome message
        welcome_msg = """
🎉 Welcome to the OAOS Development Suite!

This comprehensive toolkit provides everything you need to:
• Develop and test OAOS applications
• Customize themes and user interface
• Optimize system performance
• Manage security and privacy
• Monitor system health
• Build and extend services

Select a category above to explore the available tools.
Each tool is designed to work seamlessly with your OAOS system.

Happy developing! 🚀
"""
        
        messagebox.showinfo("Welcome to OAOS Development Suite", welcome_msg)
        self.root.mainloop()

if __name__ == "__main__":
    print("🚀 Starting OAOS Development Suite...")
    suite = OAOSDevelopmentSuite()
    suite.run()