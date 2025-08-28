#!/usr/bin/env python3
"""
OAOS Theme Designer
Interactive tool for customizing OAOS themes and layouts
"""

import tkinter as tk
from tkinter import ttk, colorchooser, messagebox, filedialog
import json
import os
from pathlib import Path

class OAOSThemeDesigner:
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("OAOS Theme Designer")
        self.root.geometry("1000x700")
        
        # Current theme data
        self.current_theme = {
            "name": "Default OAOS Theme",
            "colors": {
                "primary": "#2196F3",
                "primary_dark": "#1976D2", 
                "accent": "#FF4081",
                "background": "#FAFAFA",
                "surface": "#FFFFFF",
                "text_primary": "#212121",
                "text_secondary": "#757575",
                "divider": "#BDBDBD"
            },
            "fonts": {
                "primary": "Roboto",
                "secondary": "Roboto Light",
                "monospace": "Roboto Mono"
            },
            "layout": {
                "launcher_columns": 4,
                "launcher_rows": 5,
                "icon_size": 64,
                "padding": 16,
                "corner_radius": 8
            },
            "animations": {
                "duration": 300,
                "easing": "ease-out",
                "enabled": True
            }
        }
        
        self.setup_ui()
        
    def setup_ui(self):
        # Create main container
        main_frame = ttk.Frame(self.root)
        main_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Title
        title_label = tk.Label(main_frame, text="🎨 OAOS Theme Designer", 
                              font=('Arial', 16, 'bold'))
        title_label.pack(pady=(0, 20))
        
        # Create notebook for different sections
        self.notebook = ttk.Notebook(main_frame)
        self.notebook.pack(fill=tk.BOTH, expand=True)
        
        # Create tabs
        self.create_colors_tab()
        self.create_layout_tab()
        self.create_fonts_tab()
        self.create_animations_tab()
        self.create_preview_tab()
        
        # Control buttons
        button_frame = ttk.Frame(main_frame)
        button_frame.pack(fill=tk.X, pady=(10, 0))
        
        ttk.Button(button_frame, text="Load Theme", command=self.load_theme).pack(side=tk.LEFT, padx=5)
        ttk.Button(button_frame, text="Save Theme", command=self.save_theme).pack(side=tk.LEFT, padx=5)
        ttk.Button(button_frame, text="Apply Theme", command=self.apply_theme).pack(side=tk.LEFT, padx=5)
        ttk.Button(button_frame, text="Reset to Default", command=self.reset_theme).pack(side=tk.LEFT, padx=5)
        ttk.Button(button_frame, text="Export CSS", command=self.export_css).pack(side=tk.RIGHT, padx=5)
        
    def create_colors_tab(self):
        colors_frame = ttk.Frame(self.notebook)
        self.notebook.add(colors_frame, text="🎨 Colors")
        
        # Color palette
        tk.Label(colors_frame, text="Color Palette", font=('Arial', 12, 'bold')).pack(pady=10)
        
        self.color_vars = {}
        self.color_buttons = {}
        
        colors_grid = ttk.Frame(colors_frame)
        colors_grid.pack(pady=10)
        
        color_names = [
            ("Primary", "primary"),
            ("Primary Dark", "primary_dark"),
            ("Accent", "accent"),
            ("Background", "background"),
            ("Surface", "surface"),
            ("Text Primary", "text_primary"),
            ("Text Secondary", "text_secondary"),
            ("Divider", "divider")
        ]
        
        for i, (display_name, key) in enumerate(color_names):
            row = i // 2
            col = i % 2
            
            frame = ttk.Frame(colors_grid)
            frame.grid(row=row, column=col, padx=10, pady=5, sticky='w')
            
            tk.Label(frame, text=display_name + ":", width=12, anchor='w').pack(side=tk.LEFT)
            
            self.color_vars[key] = tk.StringVar(value=self.current_theme["colors"][key])
            
            color_button = tk.Button(frame, text="   ", width=3, 
                                   bg=self.current_theme["colors"][key],
                                   command=lambda k=key: self.choose_color(k))
            color_button.pack(side=tk.LEFT, padx=5)
            self.color_buttons[key] = color_button
            
            tk.Label(frame, textvariable=self.color_vars[key], width=8).pack(side=tk.LEFT, padx=5)
            
        # Predefined themes
        tk.Label(colors_frame, text="Predefined Themes", font=('Arial', 12, 'bold')).pack(pady=(20, 10))
        
        themes_frame = ttk.Frame(colors_frame)
        themes_frame.pack()
        
        predefined_themes = [
            ("Material Blue", {"primary": "#2196F3", "accent": "#FF4081"}),
            ("Dark Mode", {"primary": "#BB86FC", "background": "#121212", "surface": "#1E1E1E"}),
            ("Green Nature", {"primary": "#4CAF50", "accent": "#8BC34A"}),
            ("Orange Sunset", {"primary": "#FF9800", "accent": "#FF5722"}),
            ("Purple Royal", {"primary": "#9C27B0", "accent": "#E91E63"})
        ]
        
        for theme_name, colors in predefined_themes:
            ttk.Button(themes_frame, text=theme_name, 
                      command=lambda c=colors: self.apply_color_preset(c)).pack(side=tk.LEFT, padx=5)
            
    def create_layout_tab(self):
        layout_frame = ttk.Frame(self.notebook)
        self.notebook.add(layout_frame, text="📐 Layout")
        
        tk.Label(layout_frame, text="Launcher Layout", font=('Arial', 12, 'bold')).pack(pady=10)
        
        # Layout controls
        layout_controls = ttk.Frame(layout_frame)
        layout_controls.pack(pady=10)
        
        # Columns
        ttk.Label(layout_controls, text="Launcher Columns:").grid(row=0, column=0, sticky='w', padx=5, pady=5)
        self.columns_var = tk.IntVar(value=self.current_theme["layout"]["launcher_columns"])
        columns_spin = ttk.Spinbox(layout_controls, from_=3, to=6, textvariable=self.columns_var, width=10)
        columns_spin.grid(row=0, column=1, padx=5, pady=5)
        
        # Rows
        ttk.Label(layout_controls, text="Launcher Rows:").grid(row=1, column=0, sticky='w', padx=5, pady=5)
        self.rows_var = tk.IntVar(value=self.current_theme["layout"]["launcher_rows"])
        rows_spin = ttk.Spinbox(layout_controls, from_=4, to=8, textvariable=self.rows_var, width=10)
        rows_spin.grid(row=1, column=1, padx=5, pady=5)
        
        # Icon size
        ttk.Label(layout_controls, text="Icon Size (px):").grid(row=2, column=0, sticky='w', padx=5, pady=5)
        self.icon_size_var = tk.IntVar(value=self.current_theme["layout"]["icon_size"])
        icon_spin = ttk.Spinbox(layout_controls, from_=48, to=96, textvariable=self.icon_size_var, width=10)
        icon_spin.grid(row=2, column=1, padx=5, pady=5)
        
        # Padding
        ttk.Label(layout_controls, text="Padding (px):").grid(row=3, column=0, sticky='w', padx=5, pady=5)
        self.padding_var = tk.IntVar(value=self.current_theme["layout"]["padding"])
        padding_spin = ttk.Spinbox(layout_controls, from_=8, to=32, textvariable=self.padding_var, width=10)
        padding_spin.grid(row=3, column=1, padx=5, pady=5)
        
        # Corner radius
        ttk.Label(layout_controls, text="Corner Radius (px):").grid(row=4, column=0, sticky='w', padx=5, pady=5)
        self.radius_var = tk.IntVar(value=self.current_theme["layout"]["corner_radius"])
        radius_spin = ttk.Spinbox(layout_controls, from_=0, to=20, textvariable=self.radius_var, width=10)
        radius_spin.grid(row=4, column=1, padx=5, pady=5)
        
        # Layout preview
        tk.Label(layout_frame, text="Layout Preview", font=('Arial', 12, 'bold')).pack(pady=(20, 10))
        
        self.layout_canvas = tk.Canvas(layout_frame, width=300, height=400, bg='white', relief=tk.SUNKEN, bd=2)
        self.layout_canvas.pack()
        
        # Update preview when values change
        for var in [self.columns_var, self.rows_var, self.icon_size_var, self.padding_var]:
            var.trace('w', self.update_layout_preview)
            
        self.update_layout_preview()
        
    def create_fonts_tab(self):
        fonts_frame = ttk.Frame(self.notebook)
        self.notebook.add(fonts_frame, text="🔤 Fonts")
        
        tk.Label(fonts_frame, text="Font Settings", font=('Arial', 12, 'bold')).pack(pady=10)
        
        # Font controls
        font_controls = ttk.Frame(fonts_frame)
        font_controls.pack(pady=10)
        
        # Primary font
        ttk.Label(font_controls, text="Primary Font:").grid(row=0, column=0, sticky='w', padx=5, pady=5)
        self.primary_font_var = tk.StringVar(value=self.current_theme["fonts"]["primary"])
        primary_font_combo = ttk.Combobox(font_controls, textvariable=self.primary_font_var, 
                                        values=["Roboto", "Arial", "Helvetica", "Open Sans", "Lato", "Montserrat"])
        primary_font_combo.grid(row=0, column=1, padx=5, pady=5)
        
        # Secondary font
        ttk.Label(font_controls, text="Secondary Font:").grid(row=1, column=0, sticky='w', padx=5, pady=5)
        self.secondary_font_var = tk.StringVar(value=self.current_theme["fonts"]["secondary"])
        secondary_font_combo = ttk.Combobox(font_controls, textvariable=self.secondary_font_var,
                                          values=["Roboto Light", "Arial", "Helvetica Light", "Open Sans Light"])
        secondary_font_combo.grid(row=1, column=1, padx=5, pady=5)
        
        # Monospace font
        ttk.Label(font_controls, text="Monospace Font:").grid(row=2, column=0, sticky='w', padx=5, pady=5)
        self.mono_font_var = tk.StringVar(value=self.current_theme["fonts"]["monospace"])
        mono_font_combo = ttk.Combobox(font_controls, textvariable=self.mono_font_var,
                                     values=["Roboto Mono", "Courier New", "Monaco", "Consolas", "Source Code Pro"])
        mono_font_combo.grid(row=2, column=1, padx=5, pady=5)
        
        # Font preview
        tk.Label(fonts_frame, text="Font Preview", font=('Arial', 12, 'bold')).pack(pady=(20, 10))
        
        preview_frame = ttk.Frame(fonts_frame)
        preview_frame.pack(pady=10)
        
        self.font_preview_text = tk.Text(preview_frame, height=10, width=50)
        self.font_preview_text.pack()
        
        sample_text = """Primary Font: The quick brown fox jumps over the lazy dog
Secondary Font: ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789
Monospace Font: function() { return "Hello, OAOS!"; }

This is how your OAOS interface will look with the selected fonts.
Material Design principles ensure readability and accessibility."""
        
        self.font_preview_text.insert(tk.END, sample_text)
        
    def create_animations_tab(self):
        animations_frame = ttk.Frame(self.notebook)
        self.notebook.add(animations_frame, text="✨ Animations")
        
        tk.Label(animations_frame, text="Animation Settings", font=('Arial', 12, 'bold')).pack(pady=10)
        
        # Animation controls
        anim_controls = ttk.Frame(animations_frame)
        anim_controls.pack(pady=10)
        
        # Enable animations
        self.animations_enabled_var = tk.BooleanVar(value=self.current_theme["animations"]["enabled"])
        ttk.Checkbutton(anim_controls, text="Enable Animations", 
                       variable=self.animations_enabled_var).grid(row=0, column=0, columnspan=2, sticky='w', pady=5)
        
        # Duration
        ttk.Label(anim_controls, text="Animation Duration (ms):").grid(row=1, column=0, sticky='w', padx=5, pady=5)
        self.duration_var = tk.IntVar(value=self.current_theme["animations"]["duration"])
        duration_spin = ttk.Spinbox(anim_controls, from_=100, to=1000, textvariable=self.duration_var, width=10)
        duration_spin.grid(row=1, column=1, padx=5, pady=5)
        
        # Easing
        ttk.Label(anim_controls, text="Easing Function:").grid(row=2, column=0, sticky='w', padx=5, pady=5)
        self.easing_var = tk.StringVar(value=self.current_theme["animations"]["easing"])
        easing_combo = ttk.Combobox(anim_controls, textvariable=self.easing_var,
                                   values=["ease-out", "ease-in", "ease-in-out", "linear", "bounce"])
        easing_combo.grid(row=2, column=1, padx=5, pady=5)
        
        # Animation preview
        tk.Label(animations_frame, text="Animation Preview", font=('Arial', 12, 'bold')).pack(pady=(20, 10))
        
        self.anim_canvas = tk.Canvas(animations_frame, width=400, height=200, bg='white', relief=tk.SUNKEN, bd=2)
        self.anim_canvas.pack()
        
        ttk.Button(animations_frame, text="Test Animation", command=self.test_animation).pack(pady=10)
        
    def create_preview_tab(self):
        preview_frame = ttk.Frame(self.notebook)
        self.notebook.add(preview_frame, text="👁️ Preview")
        
        tk.Label(preview_frame, text="Theme Preview", font=('Arial', 12, 'bold')).pack(pady=10)
        
        # Create a mock OAOS interface
        self.preview_canvas = tk.Canvas(preview_frame, width=300, height=500, bg='white', relief=tk.SUNKEN, bd=2)
        self.preview_canvas.pack(pady=10)
        
        ttk.Button(preview_frame, text="Update Preview", command=self.update_preview).pack(pady=10)
        
        # Theme info
        info_frame = ttk.LabelFrame(preview_frame, text="Theme Information")
        info_frame.pack(fill=tk.X, padx=20, pady=10)
        
        self.theme_info_text = tk.Text(info_frame, height=8, width=40)
        self.theme_info_text.pack(padx=10, pady=10)
        
        self.update_preview()
        
    def choose_color(self, color_key):
        """Open color chooser for a specific color"""
        current_color = self.current_theme["colors"][color_key]
        color = colorchooser.askcolor(initialcolor=current_color, title=f"Choose {color_key} color")
        
        if color[1]:  # If user didn't cancel
            self.current_theme["colors"][color_key] = color[1]
            self.color_vars[color_key].set(color[1])
            self.color_buttons[color_key].config(bg=color[1])
            self.update_preview()
            
    def apply_color_preset(self, colors):
        """Apply a predefined color preset"""
        for key, value in colors.items():
            if key in self.current_theme["colors"]:
                self.current_theme["colors"][key] = value
                self.color_vars[key].set(value)
                self.color_buttons[key].config(bg=value)
        self.update_preview()
        
    def update_layout_preview(self, *args):
        """Update the layout preview canvas"""
        self.layout_canvas.delete("all")
        
        cols = self.columns_var.get()
        rows = self.rows_var.get()
        icon_size = self.icon_size_var.get()
        padding = self.padding_var.get()
        
        # Scale down for preview
        scale = 0.5
        preview_icon_size = int(icon_size * scale)
        preview_padding = int(padding * scale)
        
        canvas_width = self.layout_canvas.winfo_reqwidth()
        canvas_height = self.layout_canvas.winfo_reqheight()
        
        start_x = (canvas_width - (cols * preview_icon_size + (cols-1) * preview_padding)) // 2
        start_y = 50
        
        for row in range(rows):
            for col in range(cols):
                x = start_x + col * (preview_icon_size + preview_padding)
                y = start_y + row * (preview_icon_size + preview_padding)
                
                # Draw app icon placeholder
                self.layout_canvas.create_rectangle(
                    x, y, x + preview_icon_size, y + preview_icon_size,
                    fill=self.current_theme["colors"]["primary"],
                    outline=self.current_theme["colors"]["primary_dark"]
                )
                
    def test_animation(self):
        """Test animation with current settings"""
        self.anim_canvas.delete("all")
        
        # Create a simple animation
        rect = self.anim_canvas.create_rectangle(50, 75, 100, 125, fill=self.current_theme["colors"]["accent"])
        
        def animate_step(step):
            if step < 50:
                x = 50 + step * 6
                self.anim_canvas.coords(rect, x, 75, x + 50, 125)
                self.root.after(self.duration_var.get() // 50, lambda: animate_step(step + 1))
                
        animate_step(0)
        
    def update_preview(self):
        """Update the main preview"""
        self.preview_canvas.delete("all")
        
        # Draw mock phone interface
        bg_color = self.current_theme["colors"]["background"]
        primary_color = self.current_theme["colors"]["primary"]
        accent_color = self.current_theme["colors"]["accent"]
        
        # Status bar
        self.preview_canvas.create_rectangle(0, 0, 300, 30, fill=primary_color, outline="")
        self.preview_canvas.create_text(150, 15, text="OAOS", fill="white", font=("Arial", 10, "bold"))
        
        # App icons grid
        cols = self.columns_var.get()
        rows = min(4, self.rows_var.get())  # Limit for preview
        icon_size = 40  # Fixed size for preview
        padding = 10
        
        start_x = (300 - (cols * icon_size + (cols-1) * padding)) // 2
        start_y = 50
        
        app_names = ["Settings", "Files", "Privacy", "Security", "Browser", "Camera", "Gallery", "Music"]
        
        for i in range(min(cols * rows, len(app_names))):
            row = i // cols
            col = i % cols
            
            x = start_x + col * (icon_size + padding)
            y = start_y + row * (icon_size + padding)
            
            # App icon
            self.preview_canvas.create_rectangle(
                x, y, x + icon_size, y + icon_size,
                fill=accent_color, outline=primary_color, width=2
            )
            
            # App name
            if i < len(app_names):
                self.preview_canvas.create_text(
                    x + icon_size//2, y + icon_size + 10,
                    text=app_names[i], font=("Arial", 8),
                    fill=self.current_theme["colors"]["text_primary"]
                )
                
        # Update theme info
        self.update_theme_info()
        
    def update_theme_info(self):
        """Update theme information display"""
        # Update current theme with UI values
        self.current_theme["layout"]["launcher_columns"] = self.columns_var.get()
        self.current_theme["layout"]["launcher_rows"] = self.rows_var.get()
        self.current_theme["layout"]["icon_size"] = self.icon_size_var.get()
        self.current_theme["layout"]["padding"] = self.padding_var.get()
        self.current_theme["layout"]["corner_radius"] = self.radius_var.get()
        
        self.current_theme["fonts"]["primary"] = self.primary_font_var.get()
        self.current_theme["fonts"]["secondary"] = self.secondary_font_var.get()
        self.current_theme["fonts"]["monospace"] = self.mono_font_var.get()
        
        self.current_theme["animations"]["enabled"] = self.animations_enabled_var.get()
        self.current_theme["animations"]["duration"] = self.duration_var.get()
        self.current_theme["animations"]["easing"] = self.easing_var.get()
        
        info_text = f"""Theme: {self.current_theme['name']}

Colors:
  Primary: {self.current_theme['colors']['primary']}
  Accent: {self.current_theme['colors']['accent']}
  Background: {self.current_theme['colors']['background']}

Layout:
  Grid: {self.current_theme['layout']['launcher_columns']}x{self.current_theme['layout']['launcher_rows']}
  Icon Size: {self.current_theme['layout']['icon_size']}px
  Padding: {self.current_theme['layout']['padding']}px

Fonts:
  Primary: {self.current_theme['fonts']['primary']}
  
Animations: {'Enabled' if self.current_theme['animations']['enabled'] else 'Disabled'}
"""
        
        self.theme_info_text.delete(1.0, tk.END)
        self.theme_info_text.insert(1.0, info_text)
        
    def save_theme(self):
        """Save current theme to file"""
        self.update_theme_info()  # Ensure all values are current
        
        filename = filedialog.asksaveasfilename(
            defaultextension=".json",
            filetypes=[("JSON files", "*.json"), ("All files", "*.*")],
            title="Save OAOS Theme"
        )
        
        if filename:
            try:
                with open(filename, 'w') as f:
                    json.dump(self.current_theme, f, indent=2)
                messagebox.showinfo("Success", f"Theme saved to {filename}")
            except Exception as e:
                messagebox.showerror("Error", f"Failed to save theme: {e}")
                
    def load_theme(self):
        """Load theme from file"""
        filename = filedialog.askopenfilename(
            filetypes=[("JSON files", "*.json"), ("All files", "*.*")],
            title="Load OAOS Theme"
        )
        
        if filename:
            try:
                with open(filename, 'r') as f:
                    loaded_theme = json.load(f)
                    
                self.current_theme = loaded_theme
                self.refresh_ui_from_theme()
                messagebox.showinfo("Success", f"Theme loaded from {filename}")
            except Exception as e:
                messagebox.showerror("Error", f"Failed to load theme: {e}")
                
    def refresh_ui_from_theme(self):
        """Refresh UI controls from current theme"""
        # Update color variables and buttons
        for key, value in self.current_theme["colors"].items():
            if key in self.color_vars:
                self.color_vars[key].set(value)
                self.color_buttons[key].config(bg=value)
                
        # Update layout variables
        self.columns_var.set(self.current_theme["layout"]["launcher_columns"])
        self.rows_var.set(self.current_theme["layout"]["launcher_rows"])
        self.icon_size_var.set(self.current_theme["layout"]["icon_size"])
        self.padding_var.set(self.current_theme["layout"]["padding"])
        self.radius_var.set(self.current_theme["layout"]["corner_radius"])
        
        # Update font variables
        self.primary_font_var.set(self.current_theme["fonts"]["primary"])
        self.secondary_font_var.set(self.current_theme["fonts"]["secondary"])
        self.mono_font_var.set(self.current_theme["fonts"]["monospace"])
        
        # Update animation variables
        self.animations_enabled_var.set(self.current_theme["animations"]["enabled"])
        self.duration_var.set(self.current_theme["animations"]["duration"])
        self.easing_var.set(self.current_theme["animations"]["easing"])
        
        self.update_preview()
        
    def reset_theme(self):
        """Reset to default theme"""
        self.current_theme = {
            "name": "Default OAOS Theme",
            "colors": {
                "primary": "#2196F3",
                "primary_dark": "#1976D2", 
                "accent": "#FF4081",
                "background": "#FAFAFA",
                "surface": "#FFFFFF",
                "text_primary": "#212121",
                "text_secondary": "#757575",
                "divider": "#BDBDBD"
            },
            "fonts": {
                "primary": "Roboto",
                "secondary": "Roboto Light",
                "monospace": "Roboto Mono"
            },
            "layout": {
                "launcher_columns": 4,
                "launcher_rows": 5,
                "icon_size": 64,
                "padding": 16,
                "corner_radius": 8
            },
            "animations": {
                "duration": 300,
                "easing": "ease-out",
                "enabled": True
            }
        }
        self.refresh_ui_from_theme()
        
    def apply_theme(self):
        """Apply theme to OAOS system"""
        self.update_theme_info()
        
        # Save theme to system directory
        theme_dir = Path("system/ui_framework/themes")
        theme_dir.mkdir(exist_ok=True)
        
        theme_file = theme_dir / "current_theme.json"
        
        try:
            with open(theme_file, 'w') as f:
                json.dump(self.current_theme, f, indent=2)
                
            messagebox.showinfo("Success", "Theme applied to OAOS system!\nRestart OAOS services to see changes.")
        except Exception as e:
            messagebox.showerror("Error", f"Failed to apply theme: {e}")
            
    def export_css(self):
        """Export theme as CSS file"""
        self.update_theme_info()
        
        css_content = f"""/* OAOS Theme: {self.current_theme['name']} */

:root {{
  --primary-color: {self.current_theme['colors']['primary']};
  --primary-dark-color: {self.current_theme['colors']['primary_dark']};
  --accent-color: {self.current_theme['colors']['accent']};
  --background-color: {self.current_theme['colors']['background']};
  --surface-color: {self.current_theme['colors']['surface']};
  --text-primary-color: {self.current_theme['colors']['text_primary']};
  --text-secondary-color: {self.current_theme['colors']['text_secondary']};
  --divider-color: {self.current_theme['colors']['divider']};
  
  --primary-font: '{self.current_theme['fonts']['primary']}', sans-serif;
  --secondary-font: '{self.current_theme['fonts']['secondary']}', sans-serif;
  --monospace-font: '{self.current_theme['fonts']['monospace']}', monospace;
  
  --launcher-columns: {self.current_theme['layout']['launcher_columns']};
  --launcher-rows: {self.current_theme['layout']['launcher_rows']};
  --icon-size: {self.current_theme['layout']['icon_size']}px;
  --padding: {self.current_theme['layout']['padding']}px;
  --corner-radius: {self.current_theme['layout']['corner_radius']}px;
  
  --animation-duration: {self.current_theme['animations']['duration']}ms;
  --animation-easing: {self.current_theme['animations']['easing']};
}}

/* OAOS UI Components */
.oaos-launcher {{
  background-color: var(--background-color);
  font-family: var(--primary-font);
  display: grid;
  grid-template-columns: repeat(var(--launcher-columns), 1fr);
  gap: var(--padding);
  padding: var(--padding);
}}

.oaos-app-icon {{
  width: var(--icon-size);
  height: var(--icon-size);
  background-color: var(--accent-color);
  border-radius: var(--corner-radius);
  transition: all var(--animation-duration) var(--animation-easing);
}}

.oaos-app-icon:hover {{
  background-color: var(--primary-color);
  transform: scale(1.1);
}}

.oaos-text-primary {{
  color: var(--text-primary-color);
  font-family: var(--primary-font);
}}

.oaos-text-secondary {{
  color: var(--text-secondary-color);
  font-family: var(--secondary-font);
}}

.oaos-surface {{
  background-color: var(--surface-color);
  border-radius: var(--corner-radius);
  box-shadow: 0 2px 4px rgba(0,0,0,0.1);
}}
"""
        
        filename = filedialog.asksaveasfilename(
            defaultextension=".css",
            filetypes=[("CSS files", "*.css"), ("All files", "*.*")],
            title="Export Theme as CSS"
        )
        
        if filename:
            try:
                with open(filename, 'w') as f:
                    f.write(css_content)
                messagebox.showinfo("Success", f"Theme exported as CSS to {filename}")
            except Exception as e:
                messagebox.showerror("Error", f"Failed to export CSS: {e}")
                
    def run(self):
        self.root.mainloop()

if __name__ == "__main__":
    designer = OAOSThemeDesigner()
    designer.run()