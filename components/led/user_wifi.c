#include "user_wifi.h"
#include "user_TcpServer.h"
#include "user_udp.h"

#define TAG "WIFI"

ip4_addr_t s_ip_addr,s_gw_addr,s_netmask_addr;

//参数s　0：初始化，　1：已连接
static void log_display(int s)
{
  //显示连接的wifi信息
#ifdef WIFI_AP 
  ESP_LOGI(TAG, "ssid:%s",DEFAULT_SSID);  
  ESP_LOGI(TAG, "psw:%s",DEFAULT_PWD); 
#else
  ESP_LOGI(TAG, "ssid:%s",DEFAULT_SSID); 
  ESP_LOGI(TAG, "psw:%s",DEFAULT_PWD);
#endif
  if(1==s)
  {
    //已连接
    ESP_LOGI(TAG, "ip:%s      ",ip4addr_ntoa((const ip4_addr_t *)&s_ip_addr)); 
    ESP_LOGI(TAG, "port:%d     ",TCP_SERVER_PORT);   
  }
  else
  {
    ESP_LOGI(TAG,"wifi connecting......");
  }
}

// wifi事件处理函数
// ctx     :表示传入的事件类型对应所携带的参数
// event   :表示传入的事件类型
// ESP_OK  : succeed
// 其他    :失败
static esp_err_t event_handler(void *ctx, system_event_t *event)
{
    switch (event->event_id)
    {
    case SYSTEM_EVENT_AP_START:
      {
        tcpip_adapter_ip_info_t ipInfo;
        printf("\nwifi_softap_start\n");
        ESP_ERROR_CHECK(tcpip_adapter_set_hostname(TCPIP_ADAPTER_IF_AP, "ESP32S3AP"));
        ESP_ERROR_CHECK(tcpip_adapter_get_ip_info(TCPIP_ADAPTER_IF_AP,&ipInfo));
        s_ip_addr=ipInfo.ip;
        s_gw_addr=ipInfo.gw;
        s_netmask_addr=ipInfo.netmask;

        log_display(1);
      }
        break;
    case SYSTEM_EVENT_AP_STACONNECTED:
        printf("station:"MACSTR" join, AID=%d.\r\n",
                 MAC2STR(event->event_info.sta_connected.mac),
                 event->event_info.sta_connected.aid);

        //有客户端连接，启动TCP服务器
        xEventGroupSetBits(tcp_event_group, WIFI_CONNECTED_BIT);
        create_udp();  //启动udp通信
        break;

    case SYSTEM_EVENT_AP_STADISCONNECTED:
        printf("station:"MACSTR"leave, AID=%d.\r\n",
                 MAC2STR(event->event_info.sta_disconnected.mac),
                 event->event_info.sta_disconnected.aid);

        //客户端断开，重新建立server
        g_rxtx_need_restart = true;
        xEventGroupClearBits(tcp_event_group, WIFI_CONNECTED_BIT);
        break;


    case SYSTEM_EVENT_STA_START:
    	printf("sta start.\r\n");
    	ESP_ERROR_CHECK(tcpip_adapter_set_hostname(TCPIP_ADAPTER_IF_STA, "ESP32S3AP"));
    	esp_wifi_connect();
    	break;
    case SYSTEM_EVENT_STA_CONNECTED:
      printf("SYSTEM_EVENT_STA_CONNECTED.\r\n");
      break;
    case SYSTEM_EVENT_STA_GOT_IP:
    	printf("\r\nip:%s.\r\n",ip4addr_ntoa((const ip4_addr_t *)&event->event_info.got_ip.ip_info.ip));
    	printf("gw:%s.\r\n",ip4addr_ntoa((const ip4_addr_t *)&event->event_info.got_ip.ip_info.gw));
    	printf("netmask:%s.\r\n",ip4addr_ntoa((const ip4_addr_t *)&event->event_info.got_ip.ip_info.netmask));

    	s_ip_addr.addr = event->event_info.got_ip.ip_info.ip.addr;//保存IP
    	s_gw_addr.addr = event->event_info.got_ip.ip_info.gw.addr;//保存网关
    	s_netmask_addr.addr = event->event_info.got_ip.ip_info.netmask.addr;//保存掩码
    	log_display(1);

      //连接上有客户端连接，启动TCP服务器
      xEventGroupSetBits(tcp_event_group, WIFI_CONNECTED_BIT);
      create_udp();  //启动udp通信
    	break;
    case SYSTEM_EVENT_STA_DISCONNECTED:
    	esp_wifi_connect();

      //重新建立server
      g_rxtx_need_restart = true;
      xEventGroupClearBits(tcp_event_group, WIFI_CONNECTED_BIT);
    	break;


    default:
        break;
    }
    return ESP_OK;
}

//启动WIFI的AP
void wifi_init_ap()
{
    log_display(0);
    tcpip_adapter_init();//tcp/IP配置

#ifdef ESP32_STATIC_IP
    ESP_ERROR_CHECK(tcpip_adapter_dhcps_stop(TCPIP_ADAPTER_IF_AP));
    tcpip_adapter_ip_info_t ipInfo;

    inet_pton(AF_INET,DEVICE_IP,&ipInfo.ip);
    inet_pton(AF_INET,DEVICE_IP,&ipInfo.gw);
    inet_pton(AF_INET,DEVICE_NETMASK,&ipInfo.netmask);
    ESP_ERROR_CHECK(tcpip_adapter_set_ip_info(TCPIP_ADAPTER_IF_AP,&ipInfo));
    tcpip_adapter_dhcps_start(TCPIP_ADAPTER_IF_AP);
#endif

    ESP_ERROR_CHECK(esp_event_loop_init(event_handler, NULL));//设置wifi事件回调函数

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));//wifi默认初始化
    wifi_config_t wifi_config = {
        .ap = {
            .ssid = DEFAULT_SSID,
            .ssid_len = 0,
            .max_connection = 1,//最多只能被4个station同时连接
            .password = DEFAULT_PWD,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));//设置wifi工作模式为AP
    ESP_ERROR_CHECK(esp_wifi_set_config(ESP_IF_WIFI_AP, &wifi_config));//配置AP参数
    ESP_ERROR_CHECK(esp_wifi_start());    //使能wifi
}

//启动WIFI的STA
void wifi_init_sta()
{
    log_display(0);
    tcpip_adapter_init();//tcp/IP配置
#ifdef ESP32_STATIC_IP
    tcpip_adapter_dhcpc_stop(TCPIP_ADAPTER_IF_STA);
    tcpip_adapter_ip_info_t ipInfo;

    inet_pton(AF_INET,DEVICE_IP,&ipInfo.ip);
    inet_pton(AF_INET,DEVICE_GW,&ipInfo.gw);
    inet_pton(AF_INET,DEVICE_NETMASK,&ipInfo.netmask);
    tcpip_adapter_set_ip_info(TCPIP_ADAPTER_IF_STA,&ipInfo);
#endif

    ESP_ERROR_CHECK(esp_event_loop_init(event_handler, NULL));//设置wifi事件回调函数

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));//wifi默认初始化
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));//NVS 用于存储 WiFi 数据.
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = DEFAULT_SSID,//
            .password = DEFAULT_PWD,
            .scan_method = WIFI_ALL_CHANNEL_SCAN,
            .sort_method = WIFI_CONNECT_AP_BY_SIGNAL,
            .threshold.rssi = -127,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));//设置wifi工作模式为STA
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));//配置AP参数
    ESP_ERROR_CHECK(esp_wifi_start());    //使能wifi
}

