#include "sl_bt_api.h"
#include "app_assert.h"
#include "app_log.h"

// Advertising set handle
static uint8_t adv_set_handle = 0xFF;

void sl_bt_on_event(sl_bt_msg_t *evt)
{
  sl_status_t sc;

  switch (SL_BT_MSG_ID(evt->header)) {
    // This event indicates the device has booted and the radio is ready
    case sl_bt_evt_system_boot_id:
    {
      app_log_info("BG22 Tag Booted Successfully!\r\n");

      // 1. Create an advertising set
      sc = sl_bt_advertiser_create_set(&adv_set_handle);
      app_assert_status(sc);

      // 2. Define strict 31-byte Eddystone UID Payload matching u-blox requirements
      uint8_t eddystone_uid_data[] = {
        // --- FLAGS OBJECT (3 bytes) ---
        0x02, 0x01, 0x06,       
        
        // --- COMPLETE LIST OF 16-BIT SERVICE UUIDS (4 bytes) ---
        0x03, 0x03, 0xAA, 0xFE, 
        
        // --- SERVICE DATA OBJECT (24 bytes) ---
        0x17,                   // Length of Service Data field (23 bytes following)
        0x16,                   // AD Type: 0x16 (Service Data - 16-bit UUID)
        0xAA, 0xFE,             // Eddystone 16-bit Service UUID
        0x00,                   // Frame Type: Eddystone-UID (0x00)
        0x00,                   // Ranging Data (Calibrated TX power at 0m, 0dBm)
        
        // --- U-BLOX NAMESPACE FILTER (10 Bytes: "NINA-B4TAG") ---
        0x4E, 0x49, 0x4E, 0x41, 0x2D, 0x42, 0x34, 0x54, 0x41, 0x47,
        
        // --- INSTANCE ID (6 Bytes) ---
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55,
        
        // --- RESERVED BYTES (2 Bytes) ---
        0x00, 0x00
      };

      // 3. Populate Extended Advertisement Payload (Strict Requirement #3)
      sc = sl_bt_extended_advertiser_set_data(adv_set_handle, sizeof(eddystone_uid_data), eddystone_uid_data);
      app_assert_status(sc);

      // 4. Populate Periodic Advertisement Payload (Strict Requirement #1)
      sc = sl_bt_periodic_advertiser_set_data(adv_set_handle, sizeof(eddystone_uid_data), eddystone_uid_data);
      app_assert_status(sc);

      // 5. Set standard Extended Advertising Timings (100ms interval)
      sc = sl_bt_advertiser_set_timing(adv_set_handle, 160, 160, 0, 0);
      app_assert_status(sc);

      // 6. START EXTENDED ADVERTISING FIRST (Establishes the Link Layer memory structures)
      sc = sl_bt_extended_advertiser_start(adv_set_handle, sl_bt_extended_advertiser_non_connectable, 0);
      app_assert_status(sc);

      // 7. START PERIODIC ADVERTISING SECOND (Safely binds to the active channel allocation)
      sc = sl_bt_periodic_advertiser_start(adv_set_handle, 160, 160, 0);
      app_assert_status(sc);

      // 8. Enable Connectionless CTE AFTER periodic advertising is active
      // Math: 160 us target length / 8 microsecond units = 20 (0x14)
      uint8_t cte_length = 20; 
      uint8_t cte_type = 0;   // 0 = AoA Constant Tone Extension
      uint8_t cte_count = 1;  // Send 1 CTE per periodic advertising interval

      sc = sl_bt_cte_transmitter_enable_connectionless_cte(
        adv_set_handle,
        cte_length,
        cte_type,
        cte_count,
        0,       // Switching pattern length is 0 (Tags use 1 TX antenna)
        NULL     // No switching pattern array needed
      );
      app_assert_status(sc);

      app_log_info("Radio active: Transmitting Extended + Periodic Beacons with 160us CTE!\r\n");
      break;
    }

    default:
      break;
  }
}