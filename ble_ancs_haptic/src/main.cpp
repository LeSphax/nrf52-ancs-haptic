/*
 * BLE ANCS Haptic Notification for Adafruit Feather nRF52832
 * 
 * Receives iOS notifications via Apple Notification Center Service (ANCS)
 * and triggers haptic feedback using a DRV2605 motor driver.
 * 
 * Hardware:
 *   - Adafruit Feather nRF52832
 *   - DRV2605 connected to I2C (SDA/SCL pins on Feather)
 *   - ERM or LRA motor connected to DRV2605
 * 
 * Based on ESP32 ANCS demo, ported to Arduino/nRF52
 */

#include <Arduino.h>
#include <bluefruit.h>
#include <Adafruit_DRV2605.h>

// ============================================================================
// Configuration
// ============================================================================

#define DEVICE_NAME       "nRF52_ANCS"
#define HAPTIC_EFFECT     16    // Effect ID for notifications (1-123, see DRV2605 datasheet)
#define HAPTIC_EFFECT_CALL 47   // Stronger effect for calls
#define AUTO_REJECT_CALLS false // Set true to auto-reject incoming calls

// ============================================================================
// Global Objects
// ============================================================================

BLEAncs bleancs;
Adafruit_DRV2605 drv;

// Track connection state
bool isConnected = false;
bool hapticReady = false;

// ============================================================================
// Haptic Functions
// ============================================================================

void hapticBuzz(uint8_t effect) {
  if (!hapticReady) {
    Serial.println("Haptic not ready, skipping buzz");
    return;
  }
  
  drv.setWaveform(0, effect);  // Play effect
  drv.setWaveform(1, 0);       // End sequence
  drv.go();
  
  Serial.print("Haptic buzz: effect ");
  Serial.println(effect);
}

void setupHaptic() {
  Serial.println("Initializing DRV2605...");
  
  if (!drv.begin()) {
    Serial.println("ERROR: DRV2605 not found on I2C!");
    Serial.println("Check wiring: SDA->SDA, SCL->SCL, VIN->3.3V, GND->GND");
    hapticReady = false;
    return;
  }
  
  // Configure for ERM motor with internal trigger
  drv.selectLibrary(1);                    // ERM library
  drv.setMode(DRV2605_MODE_INTTRIG);       // Internal trigger mode
  
  hapticReady = true;
  Serial.println("DRV2605 ready!");
  
  // Boot buzz to confirm it's working
  hapticBuzz(HAPTIC_EFFECT);
}

// ============================================================================
// ANCS Notification Callbacks
// ============================================================================

// Called when a new notification arrives
void ancs_notification_callback(AncsNotification_t* notification) {
  Serial.println("----------------------------------------");
  Serial.println("NOTIFICATION RECEIVED");
  Serial.println("----------------------------------------");
  
  // Print event type
  Serial.print("Event: ");
  switch (notification->eventID) {
    case CYCLINGPOWER_MEASUREMENT_CHAR_UUID:  // 0 = Added
      Serial.println("Added");
      break;
    case 1:  // Modified
      Serial.println("Modified");
      break;
    case 2:  // Removed
      Serial.println("Removed");
      break;
    default:
      Serial.print("Unknown (");
      Serial.print(notification->eventID);
      Serial.println(")");
  }
  
  // Print category
  Serial.print("Category: ");
  switch (notification->categoryID) {
    case CYCLINGPOWER_MEASUREMENT_CHAR_UUID:  // 0
      Serial.println("Other");
      break;
    case 1:
      Serial.println("Incoming Call");
      break;
    case 2:
      Serial.println("Missed Call");
      break;
    case 3:
      Serial.println("Voicemail");
      break;
    case 4:
      Serial.println("Social");
      break;
    case 5:
      Serial.println("Schedule");
      break;
    case 6:
      Serial.println("Email");
      break;
    case 7:
      Serial.println("News");
      break;
    case 8:
      Serial.println("Health & Fitness");
      break;
    case 9:
      Serial.println("Business & Finance");
      break;
    case 10:
      Serial.println("Location");
      break;
    case 11:
      Serial.println("Entertainment");
      break;
    default:
      Serial.print("Unknown (");
      Serial.print(notification->categoryID);
      Serial.println(")");
  }
  
  Serial.print("Category Count: ");
  Serial.println(notification->categoryCount);
  
  Serial.print("UID: ");
  Serial.println(notification->uid);
  
  // Only process new notifications
  if (notification->eventID == 0) {  // Added
    
    // Handle incoming calls
    if (notification->categoryID == 1) {  // Incoming Call
      Serial.println(">>> INCOMING CALL <<<");
      hapticBuzz(HAPTIC_EFFECT_CALL);
      
      #if AUTO_REJECT_CALLS
        Serial.println("Auto-rejecting call...");
        bleancs.actNegative(notification->uid);
      #endif
    } 
    else {
      // Regular notification - buzz and get details
      hapticBuzz(HAPTIC_EFFECT);
      
      // Request more details about this notification
      Serial.println("Requesting notification details...");
      bleancs.getNotificationAttributes(notification->uid);
    }
  }
  
  Serial.println();
}

// Called when notification attributes (title, message, etc.) are received
void ancs_data_callback(uint8_t* data, uint16_t len) {
  Serial.println("--- Notification Details ---");
  
  // The data contains attribute responses
  // Format: [CommandID][UID 4 bytes][AttributeID][Length 2 bytes][Data...]
  
  if (len < 5) {
    Serial.println("Data too short");
    return;
  }
  
  uint8_t cmdId = data[0];
  if (cmdId != 0) {  // 0 = GetNotificationAttributes response
    Serial.print("Unexpected command ID: ");
    Serial.println(cmdId);
    return;
  }
  
  // Parse attributes starting at byte 5
  uint16_t offset = 5;
  while (offset + 3 <= len) {
    uint8_t attrId = data[offset];
    uint16_t attrLen = data[offset + 1] | (data[offset + 2] << 8);
    
    if (offset + 3 + attrLen > len) {
      Serial.println("Truncated attribute data");
      break;
    }
    
    // Print attribute based on ID
    switch (attrId) {
      case 0:  // App Identifier
        Serial.print("App: ");
        break;
      case 1:  // Title
        Serial.print("Title: ");
        break;
      case 2:  // Subtitle
        Serial.print("Subtitle: ");
        break;
      case 3:  // Message
        Serial.print("Message: ");
        break;
      case 4:  // Message Size
        Serial.print("Size: ");
        break;
      case 5:  // Date
        Serial.print("Date: ");
        break;
      case 6:  // Positive Action
        Serial.print("+Action: ");
        break;
      case 7:  // Negative Action
        Serial.print("-Action: ");
        break;
      default:
        Serial.print("Attr[");
        Serial.print(attrId);
        Serial.print("]: ");
    }
    
    // Print the attribute value
    for (uint16_t i = 0; i < attrLen && (offset + 3 + i) < len; i++) {
      Serial.print((char)data[offset + 3 + i]);
    }
    Serial.println();
    
    offset += 3 + attrLen;
  }
  
  Serial.println("----------------------------");
}

// ============================================================================
// BLE Callbacks
// ============================================================================

void connect_callback(uint16_t conn_handle) {
  Serial.println("Connected!");
  isConnected = true;
  
  // Get peer info
  BLEConnection* connection = Bluefruit.Connection(conn_handle);
  char central_name[32] = {0};
  connection->getPeerName(central_name, sizeof(central_name));
  
  Serial.print("Connected to: ");
  Serial.println(central_name);
  
  Serial.println("Discovering ANCS service...");
}

void disconnect_callback(uint16_t conn_handle, uint8_t reason) {
  (void)conn_handle;
  
  Serial.print("Disconnected, reason: 0x");
  Serial.println(reason, HEX);
  
  isConnected = false;
  
  // Restart advertising
  Serial.println("Restarting advertising...");
  Bluefruit.Advertising.start(0);
}

// ============================================================================
// BLE Setup
// ============================================================================

void setupBLE() {
  Serial.println("Initializing Bluetooth...");
  
  // Initialize Bluefruit
  Bluefruit.begin();
  Bluefruit.setTxPower(4);  // Max power for better range
  Bluefruit.setName(DEVICE_NAME);
  
  // Set connection callbacks
  Bluefruit.Periph.setConnectCallback(connect_callback);
  Bluefruit.Periph.setDisconnectCallback(disconnect_callback);
  
  // Configure ANCS client
  bleancs.begin();
  bleancs.setNotificationCallback(ancs_notification_callback);
  
  // Note: Data callback for detailed attributes
  // The Bluefruit library handles attribute parsing internally,
  // but we can still get raw data if needed
  
  // Setup advertising
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  
  // Advertise as HID device (required for ANCS pairing with iOS)
  Bluefruit.Advertising.addAppearance(BLE_APPEARANCE_GENERIC_WATCH);
  
  // Include ANCS solicitation - tells iOS we want ANCS
  Bluefruit.Advertising.addService(bleancs);
  
  // Add device name to scan response
  Bluefruit.ScanResponse.addName();
  
  // Configure advertising parameters
  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setInterval(32, 244);    // in units of 0.625 ms
  Bluefruit.Advertising.setFastTimeout(30);      // seconds in fast mode
  
  // Start advertising
  Bluefruit.Advertising.start(0);  // 0 = advertise forever
  
  Serial.println("Bluetooth ready!");
  Serial.println("Advertising as: " DEVICE_NAME);
  Serial.println("Pair with your iPhone to receive notifications");
}

// ============================================================================
// Main Setup & Loop
// ============================================================================

void setup() {
  // Start serial for debugging
  Serial.begin(115200);
  
  // Wait for serial on USB boards (timeout after 2 seconds)
  uint32_t startTime = millis();
  while (!Serial && (millis() - startTime < 2000)) {
    delay(10);
  }
  
  Serial.println();
  Serial.println("=====================================");
  Serial.println("  BLE ANCS Haptic Notification");
  Serial.println("  Adafruit Feather nRF52832");
  Serial.println("=====================================");
  Serial.println();
  
  // Initialize I2C for DRV2605 (uses default SDA/SCL pins)
  Wire.begin();
  
  // Setup haptic driver
  setupHaptic();
  
  // Setup BLE with ANCS
  setupBLE();
  
  Serial.println();
  Serial.println("Setup complete! Waiting for connection...");
  Serial.println();
}

void loop() {
  // The Bluefruit library handles BLE events via callbacks
  // Nothing to do here except maybe status updates
  
  // Blink LED to show we're alive (optional)
  static uint32_t lastBlink = 0;
  if (millis() - lastBlink > 1000) {
    lastBlink = millis();
    digitalToggle(LED_RED);
  }
  
  // Could add button handling here for manual actions
  
  delay(10);  // Small delay to prevent tight loop
}

