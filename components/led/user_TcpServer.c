#include "user_TcpServer.h"
#include "tcp_commond.h"
#include "esp_task_wdt.h"


EventGroupHandle_t tcp_event_group;                     //wifi建立成功信号量
#define TAG    "TCP_SERVICE"            //打印的tag


//socket
static int server_socket = 0;                           //服务器socket
static struct sockaddr_in server_addr;                  //server地址
static struct sockaddr_in client_addr;                  //client地址
static unsigned int socklen = sizeof(client_addr);      //地址长度
static int connect_socket = 0;                          //连接socket
bool g_rxtx_need_restart = false;                       //异常后，重新连接标记

	

//获取socket错误代码
int get_socket_error_code(int socket)
{
    int result;
    u32_t optlen = sizeof(int);
    int err = getsockopt(socket, SOL_SOCKET, SO_ERROR, &result, &optlen);
    if (err == -1)
    {
        //WSAGetLastError();
        ESP_LOGE(TAG, "socket error code:%d", err);
        ESP_LOGE(TAG, "socket error code:%s", strerror(err));
        return -1;
    }
    return result;
}

//获取socket错误原因
int show_socket_error_reason(const char *str, int socket)
{
    int err = get_socket_error_code(socket);

    if (err != 0)
    {
        ESP_LOGW(TAG, "%s socket error reason %d %s", str, err, strerror(err));
    }

    return err;
}

// 关闭socket
void close_socket()
{
    close(connect_socket);
    close(server_socket);
}



//TCP接收数据任务
void server_recv_data(void *pvParameters)
{
    int len = 0;            //长度
    char databuff[1024];    //缓存
    while (1)
    {
        //清空缓存
        memset(databuff, 0x00, sizeof(databuff));
        //读取接收数据
        len = recv(connect_socket, databuff, sizeof(databuff), 0);
        g_rxtx_need_restart = false;
        if (len > 0)
        {
            //收到的数据在databuff里，长度为len
            //可以在这里增加处理

            
            //打印接收到的数据
            ESP_LOGI(TAG, "recvData: %s", databuff);
            process_command((const char *)databuff);
            //接收数据回发
            send(connect_socket, databuff, strlen(databuff), 0);
            //sendto(connect_socket, databuff , sizeof(databuff), 0, (struct sockaddr *) &remote_addr,sizeof(remote_addr));
        }
        else
        {
            //打印错误信息
            show_socket_error_reason("server_recv_data", connect_socket);
            //服务器故障，标记重连
            g_rxtx_need_restart = true;
            
            //服务器接收异常，删除接收任务
            vTaskDelete(NULL);
        }
    }
    close_socket();
    //标记重连
    g_rxtx_need_restart = true;
    vTaskDelete(NULL);
}

//建立tcp server
esp_err_t create_tcp_server(bool isCreatServer)
{
    ESP_LOGI(TAG, "func[create_tcp_server] isCreatServer %d\r\n",isCreatServer);
    //首次建立server
    if (isCreatServer)
    {
        ESP_LOGI(TAG, "server socket....,port=%d", TCP_SERVER_PORT);
        //第一步：新建socket
        server_socket = socket(AF_INET, SOCK_STREAM, 0);
        if (server_socket < 0)
        {
            show_socket_error_reason("create_server", server_socket);
            //新建失败后，关闭新建的socket，等待下次新建
            close(server_socket);
            return ESP_FAIL;
        }
        //配置新建server socket参数
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(TCP_SERVER_PORT);
        server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
        //第二步：bind:地址的绑定
        if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
        {
            show_socket_error_reason("bind_server", server_socket);
            //bind失败后，关闭新建的socket，等待下次新建
            close(server_socket);
            return ESP_FAIL;
        }
    }

    //第三步：listen
    if (listen(server_socket, 5) < 0)
    {
        show_socket_error_reason("listen_server", server_socket);
        //listen失败后，关闭新建的socket，等待下次新建
        close(server_socket);
        return ESP_FAIL;
    }
    
    //第四步：accept等待TCP　client连接
    connect_socket = accept(server_socket, (struct sockaddr *)&client_addr, &socklen);
    if (connect_socket < 0)
    {
        show_socket_error_reason("accept_server", connect_socket);
        //accept失败后，关闭新建的socket，等待下次新建
        close(server_socket);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "tcp connection established!");
    return ESP_OK;
}

// 任务：建立TCP连接并从TCP接收数据
void tcp_server_connect(void *pvParameters)
{
    tcp_event_group = xEventGroupCreate();
    
    while (1)
    {
        g_rxtx_need_restart = false;
        //第一步：等待WIFI网络连接，死等
        xEventGroupWaitBits(tcp_event_group, WIFI_CONNECTED_BIT, false, true, portMAX_DELAY);
        ESP_LOGI(TAG, "start tcp connected");

        TaskHandle_t tx_rx_task = NULL;
        //延时3S准备建立server
        vTaskDelay(3000 / portTICK_RATE_MS);
        ESP_LOGI(TAG, "create tcp server");
        //第二步：建立server
        int socket_ret = create_tcp_server(true);
        ESP_LOGI(TAG, " create tcp server over");
        if (socket_ret == ESP_FAIL)
        {
            //建立失败
            ESP_LOGI(TAG, "create tcp socket error,stop...");
            continue;
        }
        else
        {
            //建立成功
            ESP_LOGI(TAG, "create tcp socket succeed...");            
            //第三步：建立tcp接收数据任务
            if (pdPASS != xTaskCreate(&server_recv_data, "server_recv_data", 4096, NULL, 4, &tx_rx_task))
            {
                //建立失败
                ESP_LOGI(TAG, "Recv task create fail!");
            }
            else
            {
                //建立成功
                ESP_LOGI(TAG, "Recv task create succeed!");
            }

        }


        while (1)
        {

            vTaskDelay(3000 / portTICK_RATE_MS);

            //重新建立server，流程和上面一样
            if (g_rxtx_need_restart)
            {
                ESP_LOGI(TAG, "tcp server error,some client leave,restart...");
                //建立server
                if (ESP_FAIL != create_tcp_server(false))
                {
                    if (pdPASS != xTaskCreate(&server_recv_data, "server_recv_data", 4096, NULL, 4, &tx_rx_task))
                    {
                        ESP_LOGE(TAG, "tcp server Recv task create fail!");
                    }
                    else
                    {
                        ESP_LOGI(TAG, "tcp server Recv task create succeed!");
                        //重新建立完成，清除标记
                        g_rxtx_need_restart = false;
                        
                    }
                }
            }
        }
        // 定期喂看门狗（防止超时）
        esp_task_wdt_reset();
    }

    vTaskDelete(NULL);
}



	
