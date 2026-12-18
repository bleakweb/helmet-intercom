#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_bt.h"
#include "nvs_flash.h"
#include "esp_bt_main.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_gap_bt_api.h"
#include "esp_hf_client_api.h"
#include "driver/gpio.h"


void blinky(void* pvparameter){
    esp_err_t ret;
    gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);
    while(1){
        ret = gpio_set_level(GPIO_NUM_2, 1);
        if(ret != ESP_OK){
            ESP_LOGI("LED" , "failed to set LED: %s", __func__, esp_err_to_name(ret));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
        ret = gpio_set_level(GPIO_NUM_2, 0);
        if(ret != ESP_OK){
            ESP_LOGI("LED" , "failed to reset LED: %s", __func__, esp_err_to_name(ret));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}



void bt_init(void* pvparameter){

    esp_err_t ret;
    
    ret = nvs_flash_init();
    if(ret != ESP_ERR_NVS_NO_FREE_PAGES){
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_bt_controller_mem_release(ESP_BT_MODE_BLE));

    esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();

    ret = esp_bt_controller_init(&cfg);
    if(ret != ESP_OK){
        ESP_LOGI("controller" , "%s init failed, error: %s" , __func__, esp_err_to_name(ret));
    }

    ret = esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT);
    if(ret != ESP_OK)
        ESP_LOGI("CONTROLLER", "Controller init failed!, error: %s\n" , esp_err_to_name(ret));
    

    esp_bt_controller_status_t status = esp_bt_controller_get_status();
    if(status != ESP_BT_CONTROLLER_STATUS_ENABLED)
        ESP_LOGI("controller" , "func: %s, controller not enabled, error %d\n", __func__ ,status);
    else
        ESP_LOGI("controller" , "controller enabled\n");
    
    esp_bluedroid_config_t config = BT_BLUEDROID_INIT_CONFIG_DEFAULT();
    ret = esp_bluedroid_init_with_cfg(&config);
    if(ret != ESP_OK)
        ESP_LOGI("bluetroid", "%s init failed, error: %s\n" , __func__, esp_err_to_name(ret));

    ret = esp_bluedroid_enable();
    if(ret != ESP_OK)
        ESP_LOGI("BLUE", "bluetroid enabled failed, error: %s\n" , esp_err_to_name(ret));

    esp_bluedroid_status_t x = esp_bluedroid_get_status();
    if(x != ESP_BLUEDROID_STATUS_ENABLED)
        ESP_LOGI("bluedroid" , "bluedroid not enabled!, error: %d\n" , x);
    else
        ESP_LOGI("BLUEDROID" , "Bluedroid enabled succesfully!");

}

  static void gap_cb(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param)
{
    switch (event) {
    case ESP_BT_GAP_AUTH_CMPL_EVT:
        if (param->auth_cmpl.stat == ESP_BT_STATUS_SUCCESS){

            ESP_LOGI("GAP", "paired with: %s", param->auth_cmpl.device_name);
            ESP_LOGI("GAP", "address: " ESP_BD_ADDR_STR, ESP_BD_ADDR_HEX(param->auth_cmpl.bda));
        } 
        else {
            ESP_LOGE("GAP", "auth failed, status: %d", param->auth_cmpl.stat);
        }

        break;

    case ESP_BT_GAP_ACL_DISCONN_CMPL_STAT_EVT:
        if(param->acl_disconn_cmpl_stat.reason != ESP_BT_STATUS_SUCCESS){
            ESP_LOGI("GAP", "disconnected with (addr): " ESP_BD_ADDR_STR, ESP_BD_ADDR_HEX(param->acl_disconn_cmpl_stat.bda));       
        }
        else{
            ESP_LOGI("GAP", "DISCONNECTION, invalid reason!");
        }
        break;

    case ESP_BT_GAP_ACL_CONN_CMPL_STAT_EVT:
        ESP_LOGI("GAP", "status: %s", param->acl_conn_cmpl_stat.stat);
        ESP_LOGI("GAP", "handle: %d", param->acl_conn_cmpl_stat.handle);
        break;

    case ESP_BT_GAP_ENC_CHG_EVT:
        ESP_LOGI("GAP", "encryption mode change happened: %d ", param->enc_chg.enc_mode);
        break;


    default:
        ESP_LOGI("GAP", "event happened: %d", event);
        break;
    }
}  

void discoverable_init(void* pvparameter){
    esp_err_t ret;
    esp_bt_connection_mode_t connection_mode = ESP_BT_CONNECTABLE;
    esp_bt_discovery_mode_t discoverable_mode =  ESP_BT_GENERAL_DISCOVERABLE;

    ret = esp_bt_gap_register_callback(gap_cb);
    if(ret != ESP_OK){
        ESP_LOGI("GAP", "register failed: %s", esp_err_to_name(ret));
    }

    const char *name = "HELMET_INTERCOM";
    esp_bt_gap_set_device_name(name);

    ret = esp_bt_gap_set_scan_mode(connection_mode, discoverable_mode);
    if(ret != ESP_OK){
        ESP_LOGI("SCAN MODE", "%s scan failed, error: %s\n" , __func__, esp_err_to_name(ret));
    }


}

static void hf_client_cb(esp_hf_client_cb_event_t event, esp_hf_client_cb_param_t *param)
{   
    switch (event)
    {
        default: 
            ESP_LOGI("HF", "hf event: %d", event);


    }

}


void hf_profile_init(void* pvparameter){
    esp_err_t ret;
    ret = esp_hf_client_register_callback(hf_client_cb);
    if(ret != ESP_OK){
        ESP_LOGI("HF", "HF profile init failed: %s", esp_err_to_name(ret));
    }
}






void app_main(void)
{
    bt_init(NULL);
    discoverable_init(NULL);
    hf_profile_init(NULL);
    printf("END OF PROGRAM!\n");
   
    vTaskDelay(pdMS_TO_TICKS(3000));

    xTaskCreate(blinky, "blinky", 2048, NULL, 5, NULL);
    
    
}
