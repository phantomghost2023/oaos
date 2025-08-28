#include "oaos/privacy.h"
#include <string.h>

const char* oaos_privacy_permission_to_string(oaos_permission_type_t permission)
{
    switch (permission) {
        case OAOS_PERMISSION_CAMERA:
            return "Camera";
        case OAOS_PERMISSION_MICROPHONE:
            return "Microphone";
        case OAOS_PERMISSION_LOCATION:
            return "Location";
        case OAOS_PERMISSION_CONTACTS:
            return "Contacts";
        case OAOS_PERMISSION_SMS:
            return "SMS";
        case OAOS_PERMISSION_PHONE:
            return "Phone";
        case OAOS_PERMISSION_STORAGE:
            return "Storage";
        case OAOS_PERMISSION_NETWORK:
            return "Network";
        case OAOS_PERMISSION_SENSORS:
            return "Sensors";
        case OAOS_PERMISSION_CALENDAR:
            return "Calendar";
        case OAOS_PERMISSION_CALL_LOG:
            return "Call Log";
        default:
            return "Unknown";
    }
}

const char* oaos_privacy_state_to_string(oaos_permission_state_t state)
{
    switch (state) {
        case OAOS_PERMISSION_DENIED:
            return "Denied";
        case OAOS_PERMISSION_GRANTED:
            return "Granted";
        case OAOS_PERMISSION_GRANTED_ONCE:
            return "Granted Once";
        case OAOS_PERMISSION_ASK_ALWAYS:
            return "Ask Always";
        default:
            return "Unknown";
    }
}

oaos_result_t oaos_privacy_request_permission(const oaos_permission_request_t* request,
                                              oaos_permission_state_t* result)
{
    if (!request || !result) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    // Check current permission state
    oaos_permission_state_t current_state;
    oaos_result_t check_result = oaos_privacy_check_permission(&request->app_id, 
                                                               request->permission, 
                                                               &current_state);
    if (check_result != OAOS_SUCCESS) {
        return check_result;
    }
    
    // If already granted, return current state
    if (current_state == OAOS_PERMISSION_GRANTED || 
        current_state == OAOS_PERMISSION_GRANTED_ONCE) {
        *result = current_state;
        return OAOS_SUCCESS;
    }
    
    // If set to ask always or denied, we need user interaction
    // For now, we'll simulate the decision based on the permission type
    // In a real implementation, this would trigger a UI dialog
    
    oaos_permission_state_t new_state;
    
    // Simulate user decision based on permission sensitivity
    switch (request->permission) {
        case OAOS_PERMISSION_CAMERA:
        case OAOS_PERMISSION_MICROPHONE:
        case OAOS_PERMISSION_LOCATION:
            // Sensitive permissions - grant once by default
            new_state = OAOS_PERMISSION_GRANTED_ONCE;
            break;
            
        case OAOS_PERMISSION_NETWORK:
        case OAOS_PERMISSION_STORAGE:
            // Less sensitive - grant permanently
            new_state = OAOS_PERMISSION_GRANTED;
            break;
            
        default:
            // Other permissions - ask user each time
            new_state = OAOS_PERMISSION_ASK_ALWAYS;
            break;
    }
    
    // Record the permission grant
    oaos_result_t grant_result = oaos_privacy_grant_permission(&request->app_id,
                                                               request->permission,
                                                               new_state);
    if (grant_result != OAOS_SUCCESS) {
        return grant_result;
    }
    
    // Log the permission request
    oaos_data_access_event_t event = {
        .app_id = request->app_id,
        .permission = request->permission,
        .access_type = OAOS_DATA_ACCESS_READ,
        .data_description = "Permission request",
        .data_size = 0,
        .timestamp = request->timestamp,
        .allowed = (new_state != OAOS_PERMISSION_DENIED)
    };
    
    oaos_privacy_log_data_access(&event);
    
    *result = new_state;
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY", "Permission request: %s requested %s - %s",
            request->app_id.package_name,
            oaos_privacy_permission_to_string(request->permission),
            oaos_privacy_state_to_string(new_state));
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_privacy_revoke_permission(const oaos_app_id_t* app_id,
                                             oaos_permission_type_t permission)
{
    if (!app_id) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    return oaos_privacy_grant_permission(app_id, permission, OAOS_PERMISSION_DENIED);
}