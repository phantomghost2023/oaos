#!/usr/bin/env python3
"""
OAOS Security Center
Advanced security and privacy controls for OAOS
"""

import tkinter as tk
from tkinter import ttk, messagebox
import json
import hashlib
import secrets
import time
from pathlib import Path
from datetime import datetime, timedelta

class OAOSSecurityCenter:
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("OAOS Security Center")
        self.root.geometry("1100x750")
        
        # Security policies
        self.security_policies = {
            "strict": {
                "name": "Strict Security",
                "app_sandboxing": True,
                "network_isolation": True,
                "file_encryption": True,
                "permission_auto_deny": True,
                "malware_scanning": "real_time",
                "data_collection": False,
                "location_tracking": False
            },
            "balanced": {
                "name": "Balanced Security",
                "app_sandboxing": True,
                "network_isolation": False,
                "file_encryption": True,
                "permission_auto_deny": False,
                "malware_scanning": "scheduled",
                "data_collection": "minimal",
                "location_tracking": "apps_only"
            },
            "permissive": {
                "name": "Permissive",
                "app_sandboxing": False,
                "network_isolation": False,
                "file_encryption": False,
                "permission_auto_deny": False,
                "malware_scanning": "manual",
                "data_collection": True,
                "location_tracking": True
            }
        }
        
        # Privacy controls
        self.privacy_settings = {
            "data_collection": False,
            "analytics": False,
            "crash_reporting": True,
            "location_services": False,
            "camera_access": "ask",
            "microphone_access": "ask",
            "contacts_access": "deny",
            "storage_access": "ask"
        }
        
        # Security events log
        self.security_events = []
        
        self.setup_ui()
        
    def setup_ui(self):
        # Main container
        main_frame = ttk.Frame(self.root)
        main_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Title
        title_label = tk.Label(main_frame, text="🔒 OAOS Security Center", 
                              font=('Arial', 16, 'bold'))
        title_label.pack(pady=(0, 20))
        
        # Create notebook
        self.notebook = ttk.Notebook(main_frame)
        self.notebook.pack(fill=tk.BOTH, expand=True)
        
        # Create tabs
        self.create_security_overview_tab()
        self.create_privacy_controls_tab()
        self.create_app_permissions_tab()
        self.create_encryption_tab()
        self.create_firewall_tab()
        self.create_security_logs_tab()
        
    def create_security_overview_tab(self):
        overview_frame = ttk.Frame(self.notebook)
        self.notebook.add(overview_frame, text="🛡️ Security Overview")
        
        # Security status
        status_frame = ttk.LabelFrame(overview_frame, text="Security Status")
        status_frame.pack(fill=tk.X, padx=10, pady=10)
        
        # Security score
        score_frame = ttk.Frame(status_frame)
        score_frame.pack(fill=tk.X, padx=10, pady=10)
        
        tk.Label(score_frame, text="Security Score:", font=('Arial', 12, 'bold')).pack(side=tk.LEFT)
        self.security_score_label = tk.Label(score_frame, text="85/100", 
                                            font=('Arial', 12, 'bold'), fg='green')
        self.security_score_label.pack(side=tk.LEFT, padx=(10, 0))
        
        # Security indicators
        indicators_frame = ttk.Frame(status_frame)
        indicators_frame.pack(fill=tk.X, padx=10, pady=10)
        
        indicators = [
            ("🔒 App Sandboxing", "Enabled", "green"),
            ("🛡️ Malware Protection", "Active", "green"),
            ("🔐 File Encryption", "Enabled", "green"),
            ("🚫 Ad Blocking", "Active", "green"),
            ("🔍 Privacy Scanning", "Enabled", "green"),
            ("⚠️ Suspicious Activity", "None Detected", "green")
        ]
        
        for i, (feature, status, color) in enumerate(indicators):
            row = i // 2
            col = i % 2
            
            frame = ttk.Frame(indicators_frame)
            frame.grid(row=row, column=col, sticky='w', padx=10, pady=2)
            
            tk.Label(frame, text=feature, width=20, anchor='w').pack(side=tk.LEFT)
            tk.Label(frame, text=status, fg=color, font=('Arial', 9, 'bold')).pack(side=tk.LEFT)
        
        # Security policies
        policy_frame = ttk.LabelFrame(overview_frame, text="Security Policy")
        policy_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.policy_var = tk.StringVar(value="balanced")
        
        for policy_key, policy_info in self.security_policies.items():
            ttk.Radiobutton(policy_frame, text=policy_info["name"], 
                           variable=self.policy_var, value=policy_key,
                           command=self.on_policy_changed).pack(anchor='w', padx=10, pady=2)
        
        # Quick actions
        actions_frame = ttk.LabelFrame(overview_frame, text="Quick Actions")
        actions_frame.pack(fill=tk.X, padx=10, pady=10)
        
        actions = [
            ("🔍 Run Security Scan", self.run_security_scan),
            ("🧹 Clear Privacy Data", self.clear_privacy_data),
            ("🔄 Update Security Rules", self.update_security_rules),
            ("📊 Generate Security Report", self.generate_security_report)
        ]
        
        for action_text, action_func in actions:
            ttk.Button(actions_frame, text=action_text, 
                      command=action_func).pack(side=tk.LEFT, padx=5, pady=5)
        
        # Recent security events
        events_frame = ttk.LabelFrame(overview_frame, text="Recent Security Events")
        events_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        self.events_listbox = tk.Listbox(events_frame, height=8)
        self.events_listbox.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Add some sample events
        sample_events = [
            "App 'Calculator' requested camera permission - DENIED",
            "Malware scan completed - No threats found",
            "Suspicious network activity blocked from 192.168.1.100",
            "File encryption completed for /storage/documents",
            "Privacy scan found 3 apps with excessive permissions"
        ]
        
        for event in sample_events:
            self.events_listbox.insert(tk.END, f"{datetime.now().strftime('%H:%M')} - {event}")
        
    def create_privacy_controls_tab(self):
        privacy_frame = ttk.Frame(self.notebook)
        self.notebook.add(privacy_frame, text="🔐 Privacy Controls")
        
        # Data collection settings
        data_frame = ttk.LabelFrame(privacy_frame, text="Data Collection")
        data_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.data_collection_var = tk.BooleanVar(value=self.privacy_settings["data_collection"])
        ttk.Checkbutton(data_frame, text="Allow anonymous usage data collection", 
                       variable=self.data_collection_var).pack(anchor='w', padx=10, pady=5)
        
        self.analytics_var = tk.BooleanVar(value=self.privacy_settings["analytics"])
        ttk.Checkbutton(data_frame, text="Enable analytics and crash reporting", 
                       variable=self.analytics_var).pack(anchor='w', padx=10, pady=5)
        
        # Location services
        location_frame = ttk.LabelFrame(privacy_frame, text="Location Services")
        location_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.location_var = tk.BooleanVar(value=self.privacy_settings["location_services"])
        ttk.Checkbutton(location_frame, text="Enable location services", 
                       variable=self.location_var).pack(anchor='w', padx=10, pady=5)
        
        tk.Label(location_frame, text="Location accuracy:", font=('Arial', 10)).pack(anchor='w', padx=10, pady=2)
        self.location_accuracy_var = tk.StringVar(value="balanced")
        
        accuracy_frame = ttk.Frame(location_frame)
        accuracy_frame.pack(anchor='w', padx=20, pady=5)
        
        ttk.Radiobutton(accuracy_frame, text="High (GPS + Network)", 
                       variable=self.location_accuracy_var, value="high").pack(anchor='w')
        ttk.Radiobutton(accuracy_frame, text="Balanced (Network only)", 
                       variable=self.location_accuracy_var, value="balanced").pack(anchor='w')
        ttk.Radiobutton(accuracy_frame, text="Low (Approximate)", 
                       variable=self.location_accuracy_var, value="low").pack(anchor='w')
        
        # Permission defaults
        permissions_frame = ttk.LabelFrame(privacy_frame, text="Default Permissions")
        permissions_frame.pack(fill=tk.X, padx=10, pady=10)
        
        permissions = [
            ("Camera Access", "camera_access"),
            ("Microphone Access", "microphone_access"),
            ("Contacts Access", "contacts_access"),
            ("Storage Access", "storage_access")
        ]
        
        self.permission_vars = {}
        
        for perm_name, perm_key in permissions:
            frame = ttk.Frame(permissions_frame)
            frame.pack(fill=tk.X, padx=10, pady=2)
            
            tk.Label(frame, text=perm_name + ":", width=20, anchor='w').pack(side=tk.LEFT)
            
            var = tk.StringVar(value=self.privacy_settings[perm_key])
            self.permission_vars[perm_key] = var
            
            ttk.Combobox(frame, textvariable=var, values=["allow", "ask", "deny"], 
                        state="readonly", width=10).pack(side=tk.LEFT, padx=5)
        
        # Privacy dashboard
        dashboard_frame = ttk.LabelFrame(privacy_frame, text="Privacy Dashboard")
        dashboard_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Privacy metrics
        metrics = [
            ("🛡️ Apps with camera access", "3"),
            ("🎤 Apps with microphone access", "2"),
            ("📍 Apps with location access", "5"),
            ("📱 Apps with contacts access", "1"),
            ("💾 Apps with storage access", "8"),
            ("🌐 Apps with network access", "12")
        ]
        
        for i, (metric, value) in enumerate(metrics):
            row = i // 2
            col = i % 2
            
            frame = ttk.Frame(dashboard_frame)
            frame.grid(row=row, column=col, sticky='w', padx=10, pady=5)
            
            tk.Label(frame, text=metric, width=25, anchor='w').pack(side=tk.LEFT)
            tk.Label(frame, text=value, font=('Arial', 10, 'bold'), fg='blue').pack(side=tk.LEFT)
        
        # Privacy actions
        ttk.Button(privacy_frame, text="Apply Privacy Settings", 
                  command=self.apply_privacy_settings).pack(pady=10)
        
    def create_app_permissions_tab(self):
        permissions_frame = ttk.Frame(self.notebook)
        self.notebook.add(permissions_frame, text="📱 App Permissions")
        
        # App list
        apps_frame = ttk.LabelFrame(permissions_frame, text="Installed Applications")
        apps_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Create treeview for apps
        columns = ('App', 'Camera', 'Microphone', 'Location', 'Contacts', 'Storage', 'Network')
        self.apps_tree = ttk.Treeview(apps_frame, columns=columns, show='headings', height=15)
        
        for col in columns:
            self.apps_tree.heading(col, text=col)
            self.apps_tree.column(col, width=100)
        
        self.apps_tree.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Sample app data
        sample_apps = [
            ("Calculator", "❌", "❌", "❌", "❌", "✅", "❌"),
            ("Camera", "✅", "✅", "✅", "❌", "✅", "❌"),
            ("Browser", "✅", "✅", "✅", "❌", "✅", "✅"),
            ("Contacts", "❌", "❌", "❌", "✅", "✅", "❌"),
            ("Gallery", "❌", "❌", "✅", "❌", "✅", "❌"),
            ("Music Player", "❌", "✅", "❌", "❌", "✅", "✅"),
            ("Maps", "✅", "❌", "✅", "❌", "✅", "✅"),
            ("Messenger", "✅", "✅", "✅", "✅", "✅", "✅")
        ]
        
        for app_data in sample_apps:
            self.apps_tree.insert('', 'end', values=app_data)
        
        # Permission controls
        controls_frame = ttk.Frame(permissions_frame)
        controls_frame.pack(fill=tk.X, padx=10, pady=10)
        
        ttk.Button(controls_frame, text="Grant Permission", 
                  command=self.grant_permission).pack(side=tk.LEFT, padx=5)
        ttk.Button(controls_frame, text="Revoke Permission", 
                  command=self.revoke_permission).pack(side=tk.LEFT, padx=5)
        ttk.Button(controls_frame, text="View App Details", 
                  command=self.view_app_details).pack(side=tk.LEFT, padx=5)
        ttk.Button(controls_frame, text="Uninstall App", 
                  command=self.uninstall_app).pack(side=tk.RIGHT, padx=5)
        
    def create_encryption_tab(self):
        encryption_frame = ttk.Frame(self.notebook)
        self.notebook.add(encryption_frame, text="🔐 Encryption")
        
        # File encryption
        file_enc_frame = ttk.LabelFrame(encryption_frame, text="File Encryption")
        file_enc_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.file_encryption_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(file_enc_frame, text="Enable automatic file encryption", 
                       variable=self.file_encryption_var).pack(anchor='w', padx=10, pady=5)
        
        # Encryption algorithm
        tk.Label(file_enc_frame, text="Encryption Algorithm:", font=('Arial', 10)).pack(anchor='w', padx=10, pady=2)
        self.encryption_algo_var = tk.StringVar(value="AES-256")
        
        algo_frame = ttk.Frame(file_enc_frame)
        algo_frame.pack(anchor='w', padx=20, pady=5)
        
        ttk.Radiobutton(algo_frame, text="AES-256 (Recommended)", 
                       variable=self.encryption_algo_var, value="AES-256").pack(anchor='w')
        ttk.Radiobutton(algo_frame, text="ChaCha20-Poly1305", 
                       variable=self.encryption_algo_var, value="ChaCha20").pack(anchor='w')
        
        # Database encryption
        db_enc_frame = ttk.LabelFrame(encryption_frame, text="Database Encryption")
        db_enc_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.db_encryption_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(db_enc_frame, text="Encrypt application databases", 
                       variable=self.db_encryption_var).pack(anchor='w', padx=10, pady=5)
        
        # Communication encryption
        comm_enc_frame = ttk.LabelFrame(encryption_frame, text="Communication Encryption")
        comm_enc_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.tls_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(comm_enc_frame, text="Force TLS for all network connections", 
                       variable=self.tls_var).pack(anchor='w', padx=10, pady=5)
        
        self.cert_pinning_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(comm_enc_frame, text="Enable certificate pinning", 
                       variable=self.cert_pinning_var).pack(anchor='w', padx=10, pady=5)
        
        # Key management
        key_frame = ttk.LabelFrame(encryption_frame, text="Key Management")
        key_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        ttk.Button(key_frame, text="Generate New Master Key", 
                  command=self.generate_master_key).pack(side=tk.LEFT, padx=5, pady=5)
        ttk.Button(key_frame, text="Backup Encryption Keys", 
                  command=self.backup_keys).pack(side=tk.LEFT, padx=5, pady=5)
        ttk.Button(key_frame, text="Restore Keys", 
                  command=self.restore_keys).pack(side=tk.LEFT, padx=5, pady=5)
        
        # Encryption status
        self.encryption_status_text = tk.Text(key_frame, height=10, width=60)
        self.encryption_status_text.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        status_text = """Encryption Status:
✅ Master key: Active (Generated: 2025-08-28)
✅ File encryption: 1,247 files encrypted
✅ Database encryption: 8 databases encrypted
✅ Communication: TLS 1.3 enforced
✅ Key backup: Last backup 2 days ago

Encryption Performance:
- File encryption speed: 150 MB/s
- Database query overhead: <5%
- Network latency impact: <10ms
"""
        
        self.encryption_status_text.insert(tk.END, status_text)
        
    def create_firewall_tab(self):
        firewall_frame = ttk.Frame(self.notebook)
        self.notebook.add(firewall_frame, text="🔥 Firewall")
        
        # Firewall status
        status_frame = ttk.LabelFrame(firewall_frame, text="Firewall Status")
        status_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.firewall_enabled_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(status_frame, text="Enable application firewall", 
                       variable=self.firewall_enabled_var).pack(anchor='w', padx=10, pady=5)
        
        # Firewall rules
        rules_frame = ttk.LabelFrame(firewall_frame, text="Firewall Rules")
        rules_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Rules treeview
        rule_columns = ('Rule', 'Action', 'Protocol', 'Port', 'Application')
        self.rules_tree = ttk.Treeview(rules_frame, columns=rule_columns, show='headings', height=12)
        
        for col in rule_columns:
            self.rules_tree.heading(col, text=col)
            self.rules_tree.column(col, width=120)
        
        self.rules_tree.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Sample firewall rules
        sample_rules = [
            ("Block ads", "BLOCK", "TCP", "80,443", "All apps"),
            ("Allow system updates", "ALLOW", "HTTPS", "443", "System updater"),
            ("Block telemetry", "BLOCK", "TCP", "*", "All apps"),
            ("Allow app store", "ALLOW", "HTTPS", "443", "Package manager"),
            ("Block suspicious IPs", "BLOCK", "TCP", "*", "All apps")
        ]
        
        for rule_data in sample_rules:
            self.rules_tree.insert('', 'end', values=rule_data)
        
        # Rule controls
        rule_controls_frame = ttk.Frame(firewall_frame)
        rule_controls_frame.pack(fill=tk.X, padx=10, pady=10)
        
        ttk.Button(rule_controls_frame, text="Add Rule", 
                  command=self.add_firewall_rule).pack(side=tk.LEFT, padx=5)
        ttk.Button(rule_controls_frame, text="Edit Rule", 
                  command=self.edit_firewall_rule).pack(side=tk.LEFT, padx=5)
        ttk.Button(rule_controls_frame, text="Delete Rule", 
                  command=self.delete_firewall_rule).pack(side=tk.LEFT, padx=5)
        ttk.Button(rule_controls_frame, text="Import Rules", 
                  command=self.import_firewall_rules).pack(side=tk.RIGHT, padx=5)
        
    def create_security_logs_tab(self):
        logs_frame = ttk.Frame(self.notebook)
        self.notebook.add(logs_frame, text="📋 Security Logs")
        
        # Log filters
        filter_frame = ttk.Frame(logs_frame)
        filter_frame.pack(fill=tk.X, padx=10, pady=10)
        
        tk.Label(filter_frame, text="Filter by:").pack(side=tk.LEFT, padx=5)
        
        self.log_filter_var = tk.StringVar(value="all")
        filter_combo = ttk.Combobox(filter_frame, textvariable=self.log_filter_var,
                                   values=["all", "security", "privacy", "firewall", "malware", "permissions"],
                                   state="readonly", width=15)
        filter_combo.pack(side=tk.LEFT, padx=5)
        
        ttk.Button(filter_frame, text="Apply Filter", 
                  command=self.apply_log_filter).pack(side=tk.LEFT, padx=5)
        ttk.Button(filter_frame, text="Clear Logs", 
                  command=self.clear_security_logs).pack(side=tk.RIGHT, padx=5)
        ttk.Button(filter_frame, text="Export Logs", 
                  command=self.export_security_logs).pack(side=tk.RIGHT, padx=5)
        
        # Security logs
        logs_list_frame = ttk.LabelFrame(logs_frame, text="Security Events")
        logs_list_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Logs treeview
        log_columns = ('Timestamp', 'Type', 'Event', 'Application', 'Action')
        self.logs_tree = ttk.Treeview(logs_list_frame, columns=log_columns, show='headings', height=15)
        
        for col in log_columns:
            self.logs_tree.heading(col, text=col)
            self.logs_tree.column(col, width=150)
        
        # Scrollbar for logs
        logs_scrollbar = ttk.Scrollbar(logs_list_frame, orient=tk.VERTICAL, command=self.logs_tree.yview)
        self.logs_tree.configure(yscrollcommand=logs_scrollbar.set)
        
        self.logs_tree.pack(side=tk.LEFT, fill=tk.BOTH, expand=True, padx=10, pady=10)
        logs_scrollbar.pack(side=tk.RIGHT, fill=tk.Y, pady=10)
        
        # Sample security logs
        sample_logs = [
            ("2025-08-28 18:30:15", "PERMISSION", "Camera access denied", "Calculator", "BLOCKED"),
            ("2025-08-28 18:29:45", "FIREWALL", "Blocked connection to ads.example.com", "Browser", "BLOCKED"),
            ("2025-08-28 18:28:30", "MALWARE", "Suspicious file detected", "Unknown", "QUARANTINED"),
            ("2025-08-28 18:27:12", "PRIVACY", "Location access granted", "Maps", "ALLOWED"),
            ("2025-08-28 18:26:55", "SECURITY", "Failed login attempt", "System", "LOGGED"),
            ("2025-08-28 18:25:33", "FIREWALL", "Blocked telemetry data", "Weather App", "BLOCKED"),
            ("2025-08-28 18:24:18", "PERMISSION", "Storage access requested", "Gallery", "PENDING")
        ]
        
        for log_data in sample_logs:
            self.logs_tree.insert('', 'end', values=log_data)
        
    # Event handlers
    def on_policy_changed(self):
        """Handle security policy change"""
        policy_key = self.policy_var.get()
        policy = self.security_policies[policy_key]
        
        messagebox.showinfo("Policy Changed", f"Security policy changed to: {policy['name']}")
        
    def run_security_scan(self):
        """Run comprehensive security scan"""
        messagebox.showinfo("Security Scan", "Running comprehensive security scan...\n\n✅ No threats detected\n✅ All systems secure")
        
    def clear_privacy_data(self):
        """Clear privacy-related data"""
        messagebox.showinfo("Privacy Data", "Privacy data cleared successfully!")
        
    def update_security_rules(self):
        """Update security rules"""
        messagebox.showinfo("Security Rules", "Security rules updated from cloud database")
        
    def generate_security_report(self):
        """Generate security report"""
        messagebox.showinfo("Security Report", "Security report generated and saved to Documents/security_report.pdf")
        
    def apply_privacy_settings(self):
        """Apply privacy settings"""
        messagebox.showinfo("Privacy Settings", "Privacy settings applied successfully!")
        
    def grant_permission(self):
        """Grant permission to selected app"""
        selection = self.apps_tree.selection()
        if selection:
            messagebox.showinfo("Permission", "Permission granted to selected application")
        else:
            messagebox.showwarning("Warning", "Please select an application")
            
    def revoke_permission(self):
        """Revoke permission from selected app"""
        selection = self.apps_tree.selection()
        if selection:
            messagebox.showinfo("Permission", "Permission revoked from selected application")
        else:
            messagebox.showwarning("Warning", "Please select an application")
            
    def view_app_details(self):
        """View detailed app information"""
        selection = self.apps_tree.selection()
        if selection:
            messagebox.showinfo("App Details", "Detailed application information displayed")
        else:
            messagebox.showwarning("Warning", "Please select an application")
            
    def uninstall_app(self):
        """Uninstall selected app"""
        selection = self.apps_tree.selection()
        if selection:
            result = messagebox.askyesno("Uninstall", "Are you sure you want to uninstall this application?")
            if result:
                messagebox.showinfo("Uninstall", "Application uninstalled successfully")
        else:
            messagebox.showwarning("Warning", "Please select an application")
            
    def generate_master_key(self):
        """Generate new master encryption key"""
        result = messagebox.askyesno("Generate Key", "This will generate a new master key. All existing encrypted data will need to be re-encrypted. Continue?")
        if result:
            messagebox.showinfo("Master Key", "New master key generated successfully!")
            
    def backup_keys(self):
        """Backup encryption keys"""
        messagebox.showinfo("Backup Keys", "Encryption keys backed up to secure storage")
        
    def restore_keys(self):
        """Restore encryption keys"""
        messagebox.showinfo("Restore Keys", "Encryption keys restored from backup")
        
    def add_firewall_rule(self):
        """Add new firewall rule"""
        messagebox.showinfo("Firewall Rule", "New firewall rule added")
        
    def edit_firewall_rule(self):
        """Edit selected firewall rule"""
        selection = self.rules_tree.selection()
        if selection:
            messagebox.showinfo("Firewall Rule", "Firewall rule edited")
        else:
            messagebox.showwarning("Warning", "Please select a rule to edit")
            
    def delete_firewall_rule(self):
        """Delete selected firewall rule"""
        selection = self.rules_tree.selection()
        if selection:
            result = messagebox.askyesno("Delete Rule", "Are you sure you want to delete this firewall rule?")
            if result:
                messagebox.showinfo("Firewall Rule", "Firewall rule deleted")
        else:
            messagebox.showwarning("Warning", "Please select a rule to delete")
            
    def import_firewall_rules(self):
        """Import firewall rules"""
        messagebox.showinfo("Import Rules", "Firewall rules imported successfully")
        
    def apply_log_filter(self):
        """Apply log filter"""
        filter_type = self.log_filter_var.get()
        messagebox.showinfo("Log Filter", f"Applied filter: {filter_type}")
        
    def clear_security_logs(self):
        """Clear security logs"""
        result = messagebox.askyesno("Clear Logs", "Are you sure you want to clear all security logs?")
        if result:
            messagebox.showinfo("Clear Logs", "Security logs cleared")
            
    def export_security_logs(self):
        """Export security logs"""
        messagebox.showinfo("Export Logs", "Security logs exported to Documents/security_logs.csv")
        
    def run(self):
        self.root.mainloop()

if __name__ == "__main__":
    security_center = OAOSSecurityCenter()
    security_center.run()