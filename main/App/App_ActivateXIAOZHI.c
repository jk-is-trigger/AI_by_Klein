#include "App_ActivateXIAOZHI.h"
#include "Common_Config.h"
#include "Common_Debug.h"
#include <inttypes.h>
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_mac.h"
#include "cJSON.h"
#include "esp_app_desc.h"
#include "esp_random.h"
#include "App_Display.h"
#include "string.h"

#include "Dri_HTTPClient.h"

void ReceiveHTTPDataHandle(char *datas, int len); // http接收到数据处理函数
void HTTPErrorHandle(void);                       // http连接错误处理函数

#define SERVER_HTTP_URL "https://api.tenclass.net/xiaozhi/ota/"

// nvs的句柄
nvs_handle_t my_nvs_handle;
// 关于小智的激活码存储位置
char xiaozhi_activation_code[10] = {0};

/**
 * 生成 UUID v4 字符串
 * @param out_str 接收结果的缓冲区，长度至少为 37 字节
 */
static void generate_uuid_v4(char *out_str)
{
    uint8_t uuid[16];

    // 1. 获取硬件生成的随机原始字节
    esp_fill_random(uuid, 16);

    // 2. 根据 RFC 4122 修改特定位
    // 设置版本号为 4 (0100xxxx)
    uuid[6] = (uuid[6] & 0x0F) | 0x40;
    // 设置变体为 RFC 4122 (10xxxxxx)
    uuid[8] = (uuid[8] & 0x3F) | 0x80;

    // 3. 格式化输出为 8-4-4-4-12 格式
    sprintf(out_str,
            "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
            uuid[0], uuid[1], uuid[2], uuid[3],
            uuid[4], uuid[5],
            uuid[6], uuid[7],
            uuid[8], uuid[9],
            uuid[10], uuid[11], uuid[12], uuid[13], uuid[14], uuid[15]);
}

/**
 * @brief 获取激活小智所需要的请求头的DeviceId和ClientId，这里获取到的数据会存储到Common_config文件的device_id和client_id中
 * 即调用此函数，Common_config文件的device_id和client_id中的数据一定会刷新
 *
 */
static void App_ActivateXIAOZHI_GetDeviceIdAndClientId(void)
{
    // 1、打开flash查看是否有deviceID和clientID
    esp_err_t err;
    err = nvs_open("AllID", NVS_READWRITE, &my_nvs_handle);
    if (err != ESP_OK)
    {
        MY_LOGE("flash打开命名空间失败");
        return;
    }

    // 2.1、先去查看deviceID是否在flash中已经存在
    size_t read_byte_len = 0;
    nvs_get_str(my_nvs_handle, "device_id", NULL, &read_byte_len);
    if (read_byte_len > 0)
    {
        // 说明flash中有deviceID的数据，把flash里面的数据取出来放在全局变量的device_id中
        err = nvs_get_str(my_nvs_handle, "device_id", device_id, &read_byte_len);
        if (err != ESP_OK)
        {
            MY_LOGE("在flash中读取deviceID时失败");
            // 关闭flash的命名空间
            nvs_close(my_nvs_handle);
        }
    }
    else
    {
        // 说明flash中没有deviceID的数据，这个时候需要获取到设备id并把该数据存入至flash，同时将全局变量的device_id也进行赋值
        uint8_t mac_addr[6];
        esp_read_mac(mac_addr, ESP_MAC_WIFI_STA);
        sprintf(device_id, "%02x:%02x:%02x:%02x:%02x:%02x", mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
        // 将deviceID存入至flash中
        err = nvs_set_str(my_nvs_handle, "device_id", device_id);
        err = nvs_commit(my_nvs_handle); // 提交存储事务
        if (err != ESP_OK)
        {
            MY_LOGE("在flash中写入deviceID时失败");
            // 关闭flash的命名空间
            nvs_close(my_nvs_handle);
        }
    }

    // 2.2、去查看clientID是否在flash中已经存在
    read_byte_len = 0;
    nvs_get_str(my_nvs_handle, "client_id", NULL, &read_byte_len);
    if (read_byte_len > 0)
    {
        // 说明flash中有clientID的数据，把flash里面的数据取出来放在全局变量的client_id中
        err = nvs_get_str(my_nvs_handle, "client_id", client_id, &read_byte_len);
        if (err != ESP_OK)
        {
            MY_LOGE("在flash中读取clientID时失败");
            // 关闭flash的命名空间
            nvs_close(my_nvs_handle);
        }
    }
    else
    {
        // 说明flash中没有clientID的数据，这个时候需要获取到客户端id并把该数据存入至flash，同时将全局变量的client_id也进行赋值
        generate_uuid_v4(client_id);
        // 将clientID存入至flash中
        err = nvs_set_str(my_nvs_handle, "client_id", client_id);
        err = nvs_commit(my_nvs_handle); // 提交存储事务
        if (err != ESP_OK)
        {
            MY_LOGE("在flash中写入clientID时失败");
            // 关闭flash的命名空间
            nvs_close(my_nvs_handle);
        }
    }

    // 关闭flash的命名空间
    nvs_close(my_nvs_handle);
    MY_LOGD("mac_addr: %s", device_id);
}

/**
 * @brief 拼接POST请求的请求头
 *
 */
static void App_ActivateXIAOZHI_ConcatenationRequestHeaders(void)
{
    // 1、获取deviceID和clientID
    App_ActivateXIAOZHI_GetDeviceIdAndClientId();
    // 2、拼接POST请求头
    Dri_HTTPClient_AddPOSTRequestHeaderInfo("Content-Type", "application/json");
    Dri_HTTPClient_AddPOSTRequestHeaderInfo("User-Agent", "bread-compact-wifi-128x64/1.0.1");
    Dri_HTTPClient_AddPOSTRequestHeaderInfo("Device-Id", device_id);
    Dri_HTTPClient_AddPOSTRequestHeaderInfo("Client-Id", client_id);
}

/**
 * @brief 拼接POST请求的请求体
 * {
  "application": {
    "version": "1.0.1",
    "elf_sha256": "c8a8ecb6d6fbcda682494d9675cd1ead240ecf38bdde75282a42365a0e396033"
  },
  "board": {
    "type": "bread-compact-wifi",
    "name": "bread-compact-wifi-128x64",
    "ssid": "卧室",
    "rssi": -55,
    "channel": 1,
    "ip": "192.168.1.11",
    "mac": "11:22:33:44:55:66"
  }
}
 */
static void App_ActivateXIAOZHI_ConcatenationRequestBody(void)
{
    // 1、创建json大括号对象
    cJSON *root = cJSON_CreateObject();

    // 2、创建application，并将相对应属性填充完整
    cJSON *application = cJSON_CreateObject();
    cJSON_AddStringToObject(application, "version", "1.0.1");
    cJSON_AddStringToObject(application, "elf_sha256", esp_app_get_elf_sha256_str());

    // 3、创建board，并将相对应属性填充完整
    cJSON *board = cJSON_CreateObject();
    cJSON_AddStringToObject(board, "type", "bread-compact-wifi");
    cJSON_AddStringToObject(board, "name", "bread-compact-wifi-128x64");
    cJSON_AddStringToObject(board, "ssid", "hi");
    cJSON_AddNumberToObject(board, "rssi", -55);
    cJSON_AddNumberToObject(board, "channel", 1);
    cJSON_AddStringToObject(board, "ip", "192.168.1.11");
    cJSON_AddStringToObject(board, "mac", device_id);

    // 4、将board和application添加到root中
    cJSON_AddItemToObject(root, "application", application);
    cJSON_AddItemToObject(root, "board", board);

    // 5、生成json字符串，并将post请求体放置在http中进行发送
    char *json_str = cJSON_PrintUnformatted(root);
    // MY_LOGE("%s", json_str);
    Dri_HTTPClient_SendPOSTRequest(SERVER_HTTP_URL, json_str);

    // 6、回收cjson所使用的内存资源
    cJSON_Delete(root);
    free(json_str);
}

/**
 * @brief 激活小智
 *
 */
static void App_ActivateXIAOZHI_Activate(void)
{
    // App_ActivateXIAOZHI_SetXZActivateStatus(0);
    App_ActivateXIAOZHI_ConcatenationRequestHeaders();
    App_ActivateXIAOZHI_ConcatenationRequestBody();
}

/**
 * @brief 激活小智的初始化
 *
 */
void App_ActivateXIAOZHI_Init(void)
{
    // 1、初始化HTTP客户端
    Dri_HTTPClient_Init();
    // 2、注册接收到HTTP数据的处理函数
    Dri_HTTPClient_RegisterReceiveDataHandleCallBack(ReceiveHTTPDataHandle);
    // 2.1、注册http连接错误处理函数
    Dri_HTTPClient_RegisterErrorHandleCallBack(HTTPErrorHandle);
    // 3、发起激活小智请求
    App_ActivateXIAOZHI_Activate();
    // 4、阻塞等待进行小智的激活
    EventBits_t event_bits;
    while (1)
    {
        event_bits = xEventGroupWaitBits(
            sys_event_flag,
            (XIAOZHI_ACTIVATE_DATA_ERROR_FLAG | XIAOZHI_ACTIVATE_FAIL_FLAG | XIAOZHI_ACTIVATE_SUCCESS_FLAG | XIAOZHI_ACTIVATE_WEBSOCKET_ERROR_FLAG),
            pdTRUE,
            pdFALSE,
            portMAX_DELAY);

        if (((event_bits & XIAOZHI_ACTIVATE_DATA_ERROR_FLAG) != 0) || ((event_bits & XIAOZHI_ACTIVATE_FAIL_FLAG) != 0) || ((event_bits & XIAOZHI_ACTIVATE_WEBSOCKET_ERROR_FLAG) != 0))
        {
            // 1、小智没有被激活，提示用户使用激活码进行激活
            char hint[100] = {0};
            sprintf(hint, "请使用激活码：%s在小智官网进行激活", xiaozhi_activation_code);
            App_Display_SetContentText(hint);
            MY_LOGE("小智在激活的过程中可能遇到了网络不流畅，获取接收到了错误数据导致激活失败，或者用户并没有使用激活码进行激活，需进行重试");
            App_ActivateXIAOZHI_Activate();
        }
        else if (((event_bits & XIAOZHI_ACTIVATE_SUCCESS_FLAG) != 0))
        {
            // 1、小智已经激活成功，提示用户使用”你好小智“唤醒
            App_Display_SetTitleText("空闲中...");
            App_Display_SetContentText("使用\"你好,小智\"唤醒");

            // 2、小智目前是激活状态
            MY_LOGD("小智已激活");
            Dri_HTTPClient_CloseConnect();
            MY_LOGD("http client 已关闭");
            break;
        }
        vTaskDelay(8000); // 如果小智激活失败则8s之后进行重试
    }
}

/**
 * @brief 接收到的HTTP数据处理函数
 *
 * @param datas 接收到的数据
 * @param len 接收到的数据长度
 */
void ReceiveHTTPDataHandle(char *datas, int len)
{
    MY_LOGD("%.*s", len, datas);
    bool activate_code_is_exist = false;
    // 1、解析json数据
    cJSON *root = cJSON_ParseWithLength(datas, len);
    if (root == NULL)
    {
        MY_LOGE("接收到的JSON数据格式错误");
        xEventGroupSetBits(sys_event_flag, XIAOZHI_ACTIVATE_DATA_ERROR_FLAG);
        return;
    }
    // 2.1、将小智的websocket服务器的url和token存储起来
    cJSON *websocket = cJSON_GetObjectItemCaseSensitive(root, "websocket"); // 该函数在查找key的时候严格区分key的大小写，同样的单词，大写和小写不是同一个key
    if (websocket == NULL)
    {
        MY_LOGE("在解析小智服务器发来的数据时，无法解析到websocket字段");
        cJSON_Delete(root);
        xEventGroupSetBits(sys_event_flag, XIAOZHI_ACTIVATE_DATA_ERROR_FLAG);
        return;
    }
    cJSON *url = cJSON_GetObjectItemCaseSensitive(websocket, "url");
    cJSON *token = cJSON_GetObjectItemCaseSensitive(websocket, "token");
    if (url == NULL || !cJSON_IsString(url) || token == NULL || !cJSON_IsString(token))
    {
        MY_LOGE("在解析从小智服务器接收到的websocket服务器url以及token数据时，出现错误");
        cJSON_Delete(root);
        xEventGroupSetBits(sys_event_flag, XIAOZHI_ACTIVATE_DATA_ERROR_FLAG);
        return;
    }
    else
    {
        // 将小智服务器的websocket的url存储起来
        memset(xiaozhi_server_websocket_url, 0, 40);
        memcpy(xiaozhi_server_websocket_url, url->valuestring, strlen(url->valuestring));
        // 将小智服务器的websocket的token存储起来
        memset(xiaozhi_server_websocket_token, 0, 20);
        memcpy(xiaozhi_server_websocket_token, token->valuestring, strlen(token->valuestring));
        MY_LOGD("成功获取到websocket的url：%s和token：%s", xiaozhi_server_websocket_url, xiaozhi_server_websocket_token);
    }
    // 3.1、查找是否有激活字段的键
    cJSON *activation = cJSON_GetObjectItem(root, "activation");
    if (activation != NULL)
    {
        // 找到了激活码所在字段，解析该字段将code激活码存储起来
        cJSON *code = cJSON_GetObjectItem(activation, "code");
        if (code != NULL && cJSON_IsString(code))
        {
            memcpy(xiaozhi_activation_code, code->valuestring, strlen(code->valuestring));
            activate_code_is_exist = true;
            MY_LOGD("激活码：%s", xiaozhi_activation_code);
        }
        else
        {
            MY_LOGD("激活码所在字段存在，但是在解析激活码时出错");
            xEventGroupSetBits(sys_event_flag, XIAOZHI_ACTIVATE_DATA_ERROR_FLAG);
        }
    }
    else
    {
        // 没有找到激活码所在字段
        MY_LOGD("没有找到激活码所在字段");
    }
    cJSON_Delete(root);
    if (activate_code_is_exist)
    {
        // 激活码字段存在，设备没有被激活
        // 由于此时小智还是没有激活成功，还需要设置小智激活状态标记为激活失败
        xEventGroupSetBits(sys_event_flag, XIAOZHI_ACTIVATE_FAIL_FLAG);
    }
    else
    {
        // 将小智激活成功的标志位置为1
        xEventGroupSetBits(sys_event_flag, XIAOZHI_ACTIVATE_SUCCESS_FLAG);
    }
}

/**
 * @brief http连接错误处理函数
 *
 */
void HTTPErrorHandle(void)
{
    App_Display_SetContentText("等待联网");
    App_Display_SetTitleText("网络已断开...");
    MY_LOGE("http连接出现错误");
    vTaskDelay(5000); // 等待5s之后再次连接http对小智进行激活
    App_ActivateXIAOZHI_Activate();
}