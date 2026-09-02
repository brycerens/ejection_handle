#include <stdlib.h>
#include <stdio.h>
#include "esp_log.h"
#include "esp_system.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "tinyusb.h"
#include "driver/gpio.h"

#define APP_BUTTON GPIO_NUM_14
static const char *TAG = "joystick";

/************* TinyUSB descriptors ****************/

#define TUSB_DESC_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN)

/* HID report descriptor: 1 joystick button */
const uint8_t hid_report_descriptor[] = {
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x04,        // Usage (Joystick)
    0xA1, 0x01,        // Collection (Application)

    0x05, 0x09,        //   Usage Page (Button)
    0x19, 0x01,        //   Usage Minimum (Button 1)
    0x29, 0x01,        //   Usage Maximum (Button 1)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x01,        //   Report Size (1)
    0x81, 0x02,        //   Input (Data,Var,Abs)

    0x75, 0x07,        //   Report Size (7)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x03,        //   Input (Const,Var,Abs) padding

    0xC0               // End Collection
};

/************* USB string descriptors ****************/

static char serial_str[18]; // "AA:BB:CC:DD:EE:FF"

const char *hid_string_descriptor[] = {
    (char[]){0x09, 0x04},     // Language ID = English (US)
    "Bryce Rensberger",       // iManufacturer
    "F-16C Ejection Handle",  // iProduct
    serial_str,               // iSerialNumber (generated at runtime)
    "HID Joystick",           // iInterface
};

/************* Device descriptor ****************/

const tusb_desc_device_t my_device_desc = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200,       // USB 2.0
    .bDeviceClass       = 0x00,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = 64,
    .idVendor           = 0xF16C,       // VID
    .idProduct          = 0x0001,       // PID
    .bcdDevice          = 0x0100,
    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = 3,
    .bNumConfigurations = 1
};

/************* Configuration descriptor ****************/

static const uint8_t hid_configuration_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(
        1, 1, 0, TUSB_DESC_TOTAL_LEN,
        TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100
    ),
    TUD_HID_DESCRIPTOR(
        0,                     // Interface number
        4,                     // String index for interface
        false,
        sizeof(hid_report_descriptor),
        0x81,                  // EP IN
        16,
        10
    ),
};

/************* TinyUSB callbacks ****************/

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance)
{
    return hid_report_descriptor;
}

uint16_t tud_hid_get_report_cb(uint8_t instance,
                               uint8_t report_id,
                               hid_report_type_t report_type,
                               uint8_t *buffer,
                               uint16_t reqlen)
{
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance,
                           uint8_t report_id,
                           hid_report_type_t report_type,
                           uint8_t const *buffer,
                           uint16_t bufsize)
{
}

/************* Joystick report ****************/

typedef struct __attribute__((packed)) {
    uint8_t button;   // bit 0 = Button 1
} joystick_report_t;

static void send_joy_button_1(void)
{
    joystick_report_t report = {0};

    // First 2 pulses
    for (int i = 0; i < 2; i++)
    {
        report.button = 0x01;
        tud_hid_report(0, &report, sizeof(report));
        vTaskDelay(pdMS_TO_TICKS(50));

        report.button = 0x00;
        tud_hid_report(0, &report, sizeof(report));
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    // Third press
    report.button = 0x01;
    tud_hid_report(0, &report, sizeof(report));

    // Guarantee minimum 50 ms press
    vTaskDelay(pdMS_TO_TICKS(50));

    // If still holding, stay held
    while (gpio_get_level(APP_BUTTON) == 0) // active LOW
    {
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    // Release
    report.button = 0x00;
    tud_hid_report(0, &report, sizeof(report));
}

/************* Button handling ****************/

static SemaphoreHandle_t button_sema;

static void IRAM_ATTR button_isr(void *arg)
{
    static uint32_t last_tick = 0;
    static bool pressed_state = false;

    uint32_t now = xTaskGetTickCountFromISR();
    int level = gpio_get_level(APP_BUTTON);
    bool pressed = (level == 0); // active LOW

    if (now - last_tick < pdMS_TO_TICKS(20))
        return;

    if (pressed && !pressed_state) {
        pressed_state = true;
        last_tick = now;

        BaseType_t hp = pdFALSE;
        xSemaphoreGiveFromISR(button_sema, &hp);
        if (hp) portYIELD_FROM_ISR();
    }
    else if (!pressed && pressed_state) {
        pressed_state = false;
        last_tick = now;
    }
}

static void button_task(void *arg)
{
    while (1)
    {
        xSemaphoreTake(button_sema, portMAX_DELAY);

        if (tud_mounted()) {
            send_joy_button_1();
        }

        xSemaphoreTake(button_sema, 0);
    }
}

/************* USB task ****************/

static void usb_task(void *arg)
{
    while (1) {
        tud_task();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

/************* MAIN ****************/

void app_main(void)
{
    ESP_LOGI(TAG, "Initializing 1-button joystick");

    /* Generate serial number from ESP32 base MAC */
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BASE);
    snprintf(
        serial_str,
        sizeof(serial_str),
        "%02X:%02X:%02X:%02X:%02X:%02X",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]
    );

    button_sema = xSemaphoreCreateBinary();

    gpio_config_t btn_cfg = {
        .pin_bit_mask = 1ULL << APP_BUTTON,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = true,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    gpio_config(&btn_cfg);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(APP_BUTTON, button_isr, NULL);

    const tinyusb_config_t tusb_cfg = {
        .device_descriptor = &my_device_desc,
        .string_descriptor = hid_string_descriptor,
        .string_descriptor_count =
            sizeof(hid_string_descriptor) / sizeof(hid_string_descriptor[0]),
        .external_phy = false,
        .configuration_descriptor = hid_configuration_descriptor,
    };
    ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));

    xTaskCreate(usb_task, "usb_task", 4096, NULL, 6, NULL);
    xTaskCreate(button_task, "button_task", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "Joystick ready");
}