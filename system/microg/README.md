# OAOS microG Services

A privacy-focused, open-source replacement for Google Play Services, providing essential Android compatibility APIs without Google dependencies.

## Overview

The OAOS microG Services implementation provides:

- **Location Services**: GPS and network-based location without Google servers
- **Push Notifications**: Open protocol push messaging system
- **Account Management**: Authentication and token management
- **Google Play Services Compatibility**: API compatibility for Android apps

## Features

### Location Services
- GPS and network-based positioning
- Configurable update intervals and accuracy
- Privacy-focused (no data sent to Google)
- Compatible with Android Location API

### Push Notifications
- Open protocol implementation (no Google dependencies)
- App registration and token management
- Upstream and downstream messaging
- Message persistence and delivery guarantees

### Account Management
- Multi-account support
- OAuth2 token management
- Secure credential storage
- Account type extensibility

### Google Play Services Compatibility
- Emulates Google Play Services APIs
- Version compatibility reporting
- Graceful fallback for unsupported features
- No data collection or transmission to Google

## Architecture

```
┌─────────────────┐    ┌─────────────────┐
│   Android App   │    │   Native App    │
└─────────┬───────┘    └─────────┬───────┘
          │                      │
          └──────────┬───────────┘
                     │
          ┌─────────────────────┐
          │  microG Client API  │
          └─────────┬───────────┘
                    │
          ┌─────────────────────┐
          │   microG Core       │
          │  - Location Mgr     │
          │  - Push Service     │
          │  - Account Mgr      │
          │  - GMS Compat       │
          └─────────┬───────────┘
                    │
          ┌─────────────────────┐
          │  System Services    │
          │  - Privacy Mgr      │
          │  - Security Mgr     │
          └─────────────────────┘
```

## Building

### Prerequisites
- CMake 3.16 or later
- GCC or Clang with C11 support
- pthread library

### Build Steps
```bash
mkdir build
cd build
cmake ..
make
```

### Install
```bash
sudo make install
```

## Usage

### Basic Initialization
```c
#include <oaos/microg.h>

int main() {
    // Initialize microG services
    if (oaos_microg_init() != OAOS_MICROG_SUCCESS) {
        fprintf(stderr, "Failed to initialize microG\n");
        return 1;
    }
    
    // Use services...
    
    // Cleanup
    oaos_microg_cleanup();
    return 0;
}
```

### Location Services
```c
void location_callback(const oaos_location_t* location, void* user_data) {
    printf("Location: %.6f, %.6f (accuracy: %.2f m)\n",
           location->latitude, location->longitude, location->accuracy);
}

// Request location updates
oaos_location_request_t request = {
    .priority = 1,           // High accuracy
    .interval = 10000,       // 10 seconds
    .fastest_interval = 5000, // 5 seconds
    .smallest_displacement = 10.0f
};

oaos_location_request_updates(&request, location_callback, NULL);
```

### Push Notifications
```c
void push_callback(const oaos_push_message_t* message, void* user_data) {
    printf("Push message: %s - %s\n", message->title, message->body);
}

// Register for push notifications
oaos_push_registration_t* registration;
oaos_push_register("com.example.app", "sender123", &registration);

// Set callback for incoming messages
oaos_push_set_callback(push_callback, NULL);
```

### Account Management
```c
// Add account
oaos_account_add("user@example.com", "com.google", "password");

// Get auth token
oaos_auth_request_t request = {
    .scope = "https://www.googleapis.com/auth/userinfo.email",
    .auth_token_type = "oauth2",
    .invalidate_cache = false
};

char* token;
oaos_account_get_auth_token("user@example.com", &request, &token);
```

## Configuration

Configuration file: `/etc/oaos/microg.conf`

Key settings:
- `location.enabled`: Enable/disable location services
- `push.enabled`: Enable/disable push notifications
- `accounts.enabled`: Enable/disable account management
- `privacy.privacy_mode`: Enable privacy-focused features

## Tools

### microg_status
Check microG services status:
```bash
microg_status --verbose --location --push --accounts
```

### microg_test
Test microG functionality:
```bash
microg_test
```

## Security

- All communication uses secure protocols (TLS)
- Account credentials are encrypted at rest
- Location data is processed locally
- No data transmitted to Google servers
- Sandboxed execution for account operations

## Privacy

- No telemetry or analytics collection
- User consent required for all data access
- Location anonymization options
- Transparent data usage reporting
- Full user control over permissions

## Compatibility

### Supported Android APIs
- Location Services API
- Google Cloud Messaging (GCM)
- Firebase Cloud Messaging (FCM)
- Account Manager API
- Auth API
- Basic Maps API

### Limitations
- Some advanced Google services not supported
- Limited offline maps functionality
- No Google-specific features (Assistant, etc.)

## Development

### API Documentation
See `include/oaos/microg.h` for complete API reference.

### Testing
```bash
make test
```

### Debugging
Enable debug logging in configuration:
```ini
[general]
debug = true
log_level = 3
```

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make changes with tests
4. Submit a pull request

## License

GPL v3 - See LICENSE file for details.

## Support

- Documentation: `/usr/share/doc/oaos-microg/`
- Issues: Report via project issue tracker
- Community: OAOS development forums