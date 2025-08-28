# Open Android OS System Integration

This directory contains the core system integration components that wire together all system services with proper IPC, orchestration, error handling, and comprehensive logging/diagnostics.

## Components

### System Integration Manager (`system_integration_manager.c`)
The central orchestration service that manages all system services, providing:
- Service lifecycle management (start, stop, restart)
- Dependency resolution and startup ordering
- Health monitoring and heartbeat tracking
- Automatic service recovery
- System-wide event coordination

### IPC Framework (`ipc_framework.c`)
Inter-process communication system providing:
- Unix domain socket-based messaging
- Message routing between services
- Connection management and authentication
- Message queuing for offline services
- Asynchronous message processing

### Event System (`event_system.c`)
System-wide event publishing and subscription:
- Loose coupling between components
- Event history and replay
- Asynchronous event processing
- Subscriber management
- Event filtering and routing

### Error Recovery (`error_recovery.c`)
Comprehensive error handling and recovery:
- Error reporting and tracking
- Automatic recovery strategies
- Service restart with backoff
- Dependency cascade recovery
- Safe mode and manual intervention

### Diagnostics (`diagnostics.c`)
System health monitoring and diagnostics:
- Service health checks
- Resource monitoring (CPU, memory, disk)
- Network connectivity tests
- Security audits
- Performance benchmarking

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                System Integration Manager                    │
├─────────────────┬─────────────────┬─────────────────────────┤
│   IPC Framework │   Event System  │   Error Recovery        │
├─────────────────┼─────────────────┼─────────────────────────┤
│   Diagnostics   │   Logging       │   Service Orchestration │
└─────────────────┴─────────────────┴─────────────────────────┘
                              │
        ┌─────────────────────┼─────────────────────┐
        │                     │                     │
   ┌────▼────┐         ┌─────▼─────┐         ┌─────▼─────┐
   │Privacy  │         │Security   │         │Update     │
   │Manager  │         │Manager    │         │Manager    │
   └─────────┘         └───────────┘         └───────────┘
        │                     │                     │
   ┌────▼────┐         ┌─────▼─────┐         ┌─────▼─────┐
   │Package  │         │UI         │         │Native     │
   │Manager  │         │Framework  │         │API        │
   └─────────┘         └───────────┘         └───────────┘
```

## Service Dependencies

Services are started in priority order with dependency resolution:

1. **Critical Priority**: Init, HAL
2. **High Priority**: Security Manager, Privacy Manager, Update Manager
3. **Normal Priority**: Package Manager, UI Framework, Native API, microG, Compatibility, Backup, Performance
4. **Low Priority**: Launcher, Settings, File Manager, Migration Tools

## IPC Protocol

### Message Structure
```c
typedef struct {
    oaos_ipc_msg_type_t type;
    oaos_service_id_t source;
    oaos_service_id_t destination;
    uint32_t sequence_id;
    size_t payload_size;
    char payload[];
} oaos_ipc_message_t;
```

### Message Types
- `SERVICE_REGISTER`: Service registration
- `SERVICE_CALL`: Service method call
- `SERVICE_RESPONSE`: Response to service call
- `EVENT_PUBLISH`: Event publication
- `HEALTH_CHECK`: Health check ping
- `ERROR_REPORT`: Error reporting

## Event System

### System Events
- `SYSTEM_STARTUP`: System initialization complete
- `SYSTEM_SHUTDOWN`: System shutdown initiated
- `SERVICE_STARTED`: Service started successfully
- `SERVICE_STOPPED`: Service stopped
- `SERVICE_ERROR`: Service error occurred
- `SECURITY_ALERT`: Security event detected
- `UPDATE_AVAILABLE`: System update available
- `LOW_MEMORY`: Low memory condition
- `LOW_BATTERY`: Low battery condition

## Error Recovery Strategies

1. **Restart Service**: Simple service restart
2. **Restart Dependencies**: Restart service and its dependencies
3. **System Restart**: Full system restart for critical failures
4. **Safe Mode**: Boot into safe mode with minimal services
5. **Manual Intervention**: Require administrator action

## Configuration

### Environment Variables
- `OAOS_LOG_LEVEL`: Logging level (TRACE, DEBUG, INFO, WARN, ERROR, FATAL)
- `OAOS_CONFIG_DIR`: Configuration directory path
- `OAOS_DATA_DIR`: Data directory path

### Configuration Files
- `/etc/oaos/system.conf`: Main system configuration
- `/etc/oaos/services.conf`: Service-specific configuration
- `/etc/oaos/logging.conf`: Logging configuration

## Building

```bash
mkdir build
cd build
cmake ..
make system_integration_manager privacy_manager security_manager update_manager
```

## Installation

```bash
sudo make install
sudo systemctl enable system_integration_manager.service
sudo systemctl start system_integration_manager.service
```

## Testing

### Unit Tests
```bash
make test
```

### Integration Tests
```bash
cd testing/integration_tests
./run_system_integration_tests.sh
```

### C++ Integration Tests
```bash
./build/testing/integration_tests/test_system_integration
```

## Monitoring

### System Health
```bash
# Check system health
oaos-diagnostics --health

# Run full diagnostics
oaos-diagnostics --full

# Check specific service
oaos-diagnostics --service privacy_manager
```

### Logs
```bash
# View system logs
tail -f /var/log/oaos/system.log

# View service-specific logs
journalctl -u privacy_manager.service -f
```

### Service Status
```bash
# Check all services
systemctl status oaos.target

# Check specific service
systemctl status privacy_manager.service
```

## Security Considerations

### Service Isolation
- Each service runs with minimal privileges
- Services use dedicated user accounts
- Filesystem access is restricted using systemd security features
- Network access is controlled per service

### IPC Security
- Unix domain sockets with permission controls
- Service authentication required
- Message validation and sanitization
- Rate limiting and DoS protection

### Error Handling Security
- Sensitive information not logged
- Error messages sanitized
- Recovery actions logged and audited
- Safe mode prevents privilege escalation

## Performance

### Resource Usage
- System Integration Manager: ~10MB RAM, minimal CPU
- IPC Framework: ~5MB RAM, low latency messaging
- Event System: ~3MB RAM, asynchronous processing
- Error Recovery: ~2MB RAM, periodic monitoring

### Scalability
- Supports up to 64 concurrent services
- Message queue size: 1000 messages
- Event history: 5000 events
- Error reports: 10000 entries

## Troubleshooting

### Common Issues

1. **Service Won't Start**
   - Check dependencies are running
   - Verify permissions on socket files
   - Check system resources (memory, disk space)
   - Review service logs

2. **IPC Communication Failures**
   - Verify socket files exist and are accessible
   - Check service registration status
   - Monitor message queue size
   - Test with diagnostic tools

3. **High Error Rates**
   - Check system resources
   - Review error recovery logs
   - Verify service health
   - Run comprehensive diagnostics

### Debug Mode
```bash
# Start with debug logging
OAOS_LOG_LEVEL=DEBUG /system/services/system_integration_manager

# Enable IPC debugging
OAOS_IPC_DEBUG=1 /system/services/system_integration_manager
```

## Contributing

1. Follow the coding standards in `CONTRIBUTING.md`
2. Add unit tests for new functionality
3. Update integration tests as needed
4. Document new configuration options
5. Test error handling and recovery scenarios

## License

This project is licensed under the GPL v3 License - see the `LICENSE` file for details.