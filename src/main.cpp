#include <M5Unified.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <WiFi.h>

//使用マイコン　M5AtomS3

//ジョイスティックからの入力値を読み取る
//X軸方向の入力をアナログピン7に
#define X_Pin 7
//Y軸方向の入力をアナログピン8に
#define Y_Pin 8

//X軸方向の読み取り値の変数を整数型に
int X_POSITION;
//Y軸方向の読み取り値の変数を整数型に
int Y_POSITION;

typedef struct {
  int x;
  int y;
  uint8_t button;
} joystick_data;

joystick_data joyData;

//送信先のMAC Addressを入力
  uint8_t mac_addr[] = {0X2C, 0XBC, 0XBB, 0X82, 0XC6, 0X38};
  //uint8_t data[4];

  //ピア（送信先）の情報を保持するための変数。
  esp_now_peer_info_t peerInfo;

  //ESP-NOWでデータを送信した後に呼び出されるコールバック関数。
  //statusの値をチェックすることで送信が成功したかが分かる。
  void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status){
    Serial.print("\r\nLast Packet Send Status:\t");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
    M5.Lcd.setTextSize(2.0);
    M5.Lcd.setTextColor(WHITE);
    M5.Lcd.setCursor(0,0);
    if (status == ESP_NOW_SEND_SUCCESS){
      M5.Lcd.println("Delivery Success");
    }else{
      M5.Lcd.println("Delivery Fail ");
    }
}

void setup() {
  //設定用の構造体を代入
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setTextSize(2.0);
  M5.Display.setTextColor(WHITE);

  X_POSITION = analogRead(X_Pin);
  Y_POSITION = analogRead(Y_Pin);

  //Wi-FiモードをWIFI_STAに変更
  //WIFi.mode()の引数にWIFI_STAを指定することで、
  //Wi-FiのモードをWIFI_STAにする。
  WiFi.mode(WIFI_STA);

  //7番ピンを入力に
  pinMode(X_Pin, INPUT);
  //8番ピンを入力に
  pinMode(Y_Pin, INPUT);

  Serial.begin(115200);

  //ESP-NOWを初期化
  //esp_now_init()を呼び出すことでESP-NOWを初期化している。
  if(esp_now_init() != ESP_OK){
    Serial.println("Error initializing ESP-NOW");
    M5.Lcd.println("Error initializing ESP-NOW");
  }else{
    Serial.println("Success ESP-NOW");
    M5.Lcd.println("Success ESP-NOW");
    delay(2500);
    ESP.restart();
  }

  //送信先を登録
  //targetAddressには送信先のMAC Addressが格納されていて、この値をpeerInfoにコピーしている。
  //memset=メモリ領域sの先頭からnバイトを文字cに設定する関数
  //memset(void *s,int c, seizof n);
  //s=メモリ領域のポインタ、c=メモリ領域に設定する文字、n=文字cを設定するバイト数
  memset(&peerInfo, 0, sizeof(peerInfo));
  memcpy(peerInfo.peer_addr, mac_addr, 6);
  peerInfo.channel = 0; //Wi-Fiのチャンネル
  peerInfo.encrypt = false; //暗号化する　しない

  //esp_now_add_peer()を呼び出すことで、送信先のアドレスを登録する。
  //送信先が2台以上あるときは、ターゲットの数だけesp_now_add_peer()が呼び出される。
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    M5.Log(ESP_LOG_ERROR, "Failed to add peer");
    return;
  }

  //データ送信時に呼び出されるコールバック関数
  //データの送信が成功したかどうかを知りたいときはコールバック関数を定義して、
  //esp_now_register_send_*cd()に渡してあげることで、ESP-NOWで送信した後に
  //コールバック関数が呼び出されて送信結果を得ることができる。
  esp_now_register_send_cb(OnDataSent);
}

void loop() {
  M5.update();

  //アナログ信号を送信
  joyData.x = analogRead(X_Pin);
  joyData.y = analogRead(Y_Pin);

  esp_err_t result = esp_now_send(mac_addr, (uint8_t *) &joyData, sizeof(joyData));

  if (result == ESP_OK) {
    Serial.println("Sent with success");
  } else {
    Serial.println("Error sending the data");
  }

  delay(100);
}