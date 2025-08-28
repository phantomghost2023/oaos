/*
 * Open Android OS Event System Implementation
 * 
 * Provides system-wide event publishing and subscription mechanism
 * for loose coupling between system components.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#include "oaos/system_integration.h"

#define MAX_EVENT_SUBSCRIBERS 1000
#define MAX_EVENT_HISTORY 5000

// Event subscriber
typedef struct event_subscriber {
    oaos_system_event_t event;
    void (*callback)(const oaos_system_event_data_t*);
    oaos_service_id_t subscriber_service;
    time_t subscribed_time;
    uint32_t events_received;
    struct event_subscriber* next;
} event_subscriber_t;

// Event history entry
typedef struct event_history_entry {
    oaos_system_event_data_t* event_data;
    time_t timestamp;
    bool processed;
} event_history_entry_t;

// Global event system state
static event_subscriber_t* g_event_subscribers = NULL;
static size_t g_subscriber_count = 0;
static pthread_mutex_t g_event_mutex = PTHREAD_MUTEX_INITIALIZER;

static event_history_entry_t g_event_history[MAX_EVENT_HISTORY];
static size_t g_event_history_count = 0;
static size_t g_event_history_index = 0;
static pthread_mutex_t g_event_history_mutex = PTHREAD_MUTEX_INITIALIZER;

// Event processing thread
static pthread_t g_event_processor_thread;
static volatile bool g_event_system_running = false;

// Event queue for asynchronous processing
typedef struct event_queue_entry {
    oaos_system_event_data_t* event_data;
    struct event_queue_entry* next;
} event_queue_entry_t;

static event_queue_entry_t* g_event_queue = NULL;
static pthread_mutex_t g_event_queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_event_queue_cond = PTHREAD_COND_INITIALIZER;

// Function declarations
static void* event_processor_thread_func(void* arg);
static void process_event(const oaos_system_event_data_t* event_data);
static void add_to_event_history(const oaos_system_event_data_t* event_data);
static int queue_event_for_processing(const oaos_system_event_data_t* event_data);
static const char* event_type_to_string(oaos_system_event_t event);

int oaos_event_init(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT_SYSTEM", "Initializing event system");
    
    // Initialize event history
    memset(g_event_history, 0, sizeof(g_event_history));
    
    g_event_system_running = true;
    
    // Start event processor thread
    if (pthread_create(&g_event_processor_thread, NULL, event_processor_thread_func, NULL) != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "EVENT_SYSTEM", 
                 "Failed to create event processor thread");
        return -1;
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT_SYSTEM", "Event system initialized successfully");
    return 0;
}

void oaos_event_cleanup(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT_SYSTEM", "Cleaning up event system");
    
    g_event_system_running = false;
    
    // Wake up event processor
    pthread_cond_broadcast(&g_event_queue_cond);
    
    // Wait for event processor to finish
    pthread_join(g_event_processor_thread, NULL);
    
    // Cleanup subscribers
    pthread_mutex_lock(&g_event_mutex);
    event_subscriber_t* subscriber = g_event_subscribers;
    while (subscriber) {
        event_subscriber_t* next = subscriber->next;
        free(subscriber);
        subscriber = next;
    }
    g_event_subscribers = NULL;
    g_subscriber_count = 0;
    pthread_mutex_unlock(&g_event_mutex);
    
    // Cleanup event queue
    pthread_mutex_lock(&g_event_queue_mutex);
    event_queue_entry_t* entry = g_event_queue;
    while (entry) {
        event_queue_entry_t* next = entry->next;
        free(entry->event_data);
        free(entry);
        entry = next;
    }
    g_event_queue = NULL;
    pthread_mutex_unlock(&g_event_queue_mutex);
    
    // Cleanup event history
    pthread_mutex_lock(&g_event_history_mutex);
    for (size_t i = 0; i < g_event_history_count; i++) {
        if (g_event_history[i].event_data) {
            free(g_event_history[i].event_data);
        }
    }
    memset(g_event_history, 0, sizeof(g_event_history));
    g_event_history_count = 0;
    g_event_history_index = 0;
    pthread_mutex_unlock(&g_event_history_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT_SYSTEM", "Event system cleanup completed");
}

int oaos_event_publish(oaos_system_event_t event, const void* data, size_t data_size) {
    // Create event data structure
    size_t total_size = sizeof(oaos_system_event_data_t) + data_size;
    oaos_system_event_data_t* event_data = malloc(total_size);
    if (!event_data) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "EVENT_SYSTEM", 
                 "Failed to allocate memory for event data");
        return -1;
    }
    
    event_data->type = event;
    event_data->source = OAOS_SERVICE_COUNT; // Unknown source for now
    event_data->timestamp = time(NULL);
    event_data->data_size = data_size;
    
    if (data_size > 0 && data) {
        memcpy(event_data->data, data, data_size);
    }
    
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "EVENT_SYSTEM", 
             "Publishing event: %s", event_type_to_string(event));
    
    // Add to event history
    add_to_event_history(event_data);
    
    // Queue for asynchronous processing
    if (queue_event_for_processing(event_data) != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "EVENT_SYSTEM", 
                 "Failed to queue event for processing");
        free(event_data);
        return -1;
    }
    
    return 0;
}

int oaos_event_subscribe(oaos_system_event_t event, 
                        void (*callback)(const oaos_system_event_data_t*)) {
    if (!callback) {
        return -1;
    }
    
    pthread_mutex_lock(&g_event_mutex);
    
    if (g_subscriber_count >= MAX_EVENT_SUBSCRIBERS) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "EVENT_SYSTEM", 
                 "Maximum number of event subscribers reached");
        pthread_mutex_unlock(&g_event_mutex);
        return -1;
    }
    
    // Create new subscriber
    event_subscriber_t* subscriber = malloc(sizeof(event_subscriber_t));
    if (!subscriber) {
        pthread_mutex_unlock(&g_event_mutex);
        return -1;
    }
    
    subscriber->event = event;
    subscriber->callback = callback;
    subscriber->subscriber_service = OAOS_SERVICE_COUNT; // Unknown for now
    subscriber->subscribed_time = time(NULL);
    subscriber->events_received = 0;
    subscriber->next = g_event_subscribers;
    
    g_event_subscribers = subscriber;
    g_subscriber_count++;
    
    pthread_mutex_unlock(&g_event_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "EVENT_SYSTEM", 
             "New subscriber for event: %s", event_type_to_string(event));
    
    return 0;
}

int oaos_event_unsubscribe(oaos_system_event_t event, 
                          void (*callback)(const oaos_system_event_data_t*)) {
    if (!callback) {
        return -1;
    }
    
    pthread_mutex_lock(&g_event_mutex);
    
    event_subscriber_t* prev = NULL;
    event_subscriber_t* current = g_event_subscribers;
    
    while (current) {
        if (current->event == event && current->callback == callback) {
            // Remove subscriber
            if (prev) {
                prev->next = current->next;
            } else {
                g_event_subscribers = current->next;
            }
            
            free(current);
            g_subscriber_count--;
            
            pthread_mutex_unlock(&g_event_mutex);
            
            oaos_log(OAOS_LOG_LEVEL_DEBUG, "EVENT_SYSTEM", 
                     "Unsubscribed from event: %s", event_type_to_string(event));
            
            return 0;
        }
        
        prev = current;
        current = current->next;
    }
    
    pthread_mutex_unlock(&g_event_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_WARN, "EVENT_SYSTEM", 
             "Subscriber not found for event: %s", event_type_to_string(event));
    
    return -1;
}

static void* event_processor_thread_func(void* arg) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT_SYSTEM", "Event processor thread started");
    
    while (g_event_system_running) {
        pthread_mutex_lock(&g_event_queue_mutex);
        
        // Wait for events or timeout
        struct timespec timeout;
        clock_gettime(CLOCK_REALTIME, &timeout);
        timeout.tv_sec += 1; // 1 second timeout
        
        while (g_event_queue == NULL && g_event_system_running) {
            pthread_cond_timedwait(&g_event_queue_cond, &g_event_queue_mutex, &timeout);
        }
        
        if (!g_event_system_running) {
            pthread_mutex_unlock(&g_event_queue_mutex);
            break;
        }
        
        // Process queued events
        event_queue_entry_t* entry = g_event_queue;
        if (entry) {
            g_event_queue = entry->next;
        }
        
        pthread_mutex_unlock(&g_event_queue_mutex);
        
        if (entry) {
            process_event(entry->event_data);
            free(entry->event_data);
            free(entry);
        }
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT_SYSTEM", "Event processor thread stopped");
    return NULL;
}

static void process_event(const oaos_system_event_data_t* event_data) {
    pthread_mutex_lock(&g_event_mutex);
    
    // Find all subscribers for this event type
    event_subscriber_t* subscriber = g_event_subscribers;
    int notification_count = 0;
    
    while (subscriber) {
        if (subscriber->event == event_data->type) {
            // Call subscriber callback
            try {
                subscriber->callback(event_data);
                subscriber->events_received++;
                notification_count++;
            } catch (...) {
                oaos_log(OAOS_LOG_LEVEL_ERROR, "EVENT_SYSTEM", 
                         "Exception in event callback for event: %s", 
                         event_type_to_string(event_data->type));
            }
        }
        subscriber = subscriber->next;
    }
    
    pthread_mutex_unlock(&g_event_mutex);
    
    if (notification_count > 0) {
        oaos_log(OAOS_LOG_LEVEL_DEBUG, "EVENT_SYSTEM", 
                 "Event %s processed, notified %d subscribers", 
                 event_type_to_string(event_data->type), notification_count);
    }
}

static void add_to_event_history(const oaos_system_event_data_t* event_data) {
    pthread_mutex_lock(&g_event_history_mutex);
    
    // Copy event data
    size_t total_size = sizeof(oaos_system_event_data_t) + event_data->data_size;
    oaos_system_event_data_t* event_copy = malloc(total_size);
    if (!event_copy) {
        pthread_mutex_unlock(&g_event_history_mutex);
        return;
    }
    
    memcpy(event_copy, event_data, total_size);
    
    // Add to circular buffer
    event_history_entry_t* entry = &g_event_history[g_event_history_index];
    
    // Free existing event data if any
    if (entry->event_data) {
        free(entry->event_data);
    }
    
    entry->event_data = event_copy;
    entry->timestamp = time(NULL);
    entry->processed = false;
    
    g_event_history_index = (g_event_history_index + 1) % MAX_EVENT_HISTORY;
    if (g_event_history_count < MAX_EVENT_HISTORY) {
        g_event_history_count++;
    }
    
    pthread_mutex_unlock(&g_event_history_mutex);
}

static int queue_event_for_processing(const oaos_system_event_data_t* event_data) {
    pthread_mutex_lock(&g_event_queue_mutex);
    
    // Create queue entry
    event_queue_entry_t* entry = malloc(sizeof(event_queue_entry_t));
    if (!entry) {
        pthread_mutex_unlock(&g_event_queue_mutex);
        return -1;
    }
    
    // Copy event data
    size_t total_size = sizeof(oaos_system_event_data_t) + event_data->data_size;
    entry->event_data = malloc(total_size);
    if (!entry->event_data) {
        free(entry);
        pthread_mutex_unlock(&g_event_queue_mutex);
        return -1;
    }
    
    memcpy(entry->event_data, event_data, total_size);
    entry->next = NULL;
    
    // Add to queue
    if (!g_event_queue) {
        g_event_queue = entry;
    } else {
        event_queue_entry_t* last = g_event_queue;
        while (last->next) {
            last = last->next;
        }
        last->next = entry;
    }
    
    pthread_cond_signal(&g_event_queue_cond);
    pthread_mutex_unlock(&g_event_queue_mutex);
    
    return 0;
}

static const char* event_type_to_string(oaos_system_event_t event) {
    switch (event) {
        case OAOS_EVENT_SYSTEM_STARTUP: return "SYSTEM_STARTUP";
        case OAOS_EVENT_SYSTEM_SHUTDOWN: return "SYSTEM_SHUTDOWN";
        case OAOS_EVENT_SERVICE_STARTED: return "SERVICE_STARTED";
        case OAOS_EVENT_SERVICE_STOPPED: return "SERVICE_STOPPED";
        case OAOS_EVENT_SERVICE_ERROR: return "SERVICE_ERROR";
        case OAOS_EVENT_PERMISSION_REQUESTED: return "PERMISSION_REQUESTED";
        case OAOS_EVENT_SECURITY_ALERT: return "SECURITY_ALERT";
        case OAOS_EVENT_UPDATE_AVAILABLE: return "UPDATE_AVAILABLE";
        case OAOS_EVENT_LOW_MEMORY: return "LOW_MEMORY";
        case OAOS_EVENT_LOW_BATTERY: return "LOW_BATTERY";
        case OAOS_EVENT_NETWORK_CHANGED: return "NETWORK_CHANGED";
        case OAOS_EVENT_USER_LOGIN: return "USER_LOGIN";
        case OAOS_EVENT_USER_LOGOUT: return "USER_LOGOUT";
        default: return "UNKNOWN";
    }
}

// Additional utility functions for event system management
int oaos_event_get_subscriber_count(oaos_system_event_t event) {
    pthread_mutex_lock(&g_event_mutex);
    
    int count = 0;
    event_subscriber_t* subscriber = g_event_subscribers;
    
    while (subscriber) {
        if (subscriber->event == event) {
            count++;
        }
        subscriber = subscriber->next;
    }
    
    pthread_mutex_unlock(&g_event_mutex);
    return count;
}

oaos_system_event_data_t** oaos_event_get_recent_events(size_t max_count, size_t* actual_count) {
    pthread_mutex_lock(&g_event_history_mutex);
    
    size_t count = (max_count < g_event_history_count) ? max_count : g_event_history_count;
    if (count == 0) {
        *actual_count = 0;
        pthread_mutex_unlock(&g_event_history_mutex);
        return NULL;
    }
    
    oaos_system_event_data_t** events = malloc(count * sizeof(oaos_system_event_data_t*));
    if (!events) {
        *actual_count = 0;
        pthread_mutex_unlock(&g_event_history_mutex);
        return NULL;
    }
    
    // Copy most recent events
    size_t start_index = (g_event_history_index + MAX_EVENT_HISTORY - count) % MAX_EVENT_HISTORY;
    
    for (size_t i = 0; i < count; i++) {
        size_t index = (start_index + i) % MAX_EVENT_HISTORY;
        
        if (g_event_history[index].event_data) {
            size_t total_size = sizeof(oaos_system_event_data_t) + 
                               g_event_history[index].event_data->data_size;
            events[i] = malloc(total_size);
            if (events[i]) {
                memcpy(events[i], g_event_history[index].event_data, total_size);
            }
        } else {
            events[i] = NULL;
        }
    }
    
    *actual_count = count;
    pthread_mutex_unlock(&g_event_history_mutex);
    
    return events;
}