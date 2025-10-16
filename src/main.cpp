#include <Arduino.h>
#include <M5Unified.h>
#include <esp_now.h>
#include <WiFi.h>

//使用マイコン　M5AtomS3

//ジョイスティックからの入力値を読み取る
//X軸方向の入力をアナログピン7に
const int X_Pin = 7;
//Y軸方向の入力をアナログピン8に
const int Y_Pin = 8;

//X軸方向の読み取り値の変数を整数型に
int X_POS;
//Y軸方向の読み取り値の変数を整数型に
int Y_POS;

//送信先のMAC Addressを入力
  uint8_t mac_addr[] = {0X2C, 0XBC, 0XBB, 0X82, 0XC6,0X38};
  uint8_t data[4];

  //送信データの構造体
  struct ControlData{
    uint8_t x_direction;
    uint8_t y_direction;
  };

  //ピア（送信先）の情報を保持するための変数。
  esp_now_peer_info_t peerInfo;

  //ESP-NOWでデータを送信した後に呼び出されるコールバック関数。
  //statusの値をチェックすることで送信が成功したかが分かる。
  void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status){
    Serial.print("\r\nLast Packet Send Status:\t");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
    M5.Display.setTextSize(2.0);
    M5.Display.setTextColor(WHITE);
    M5.Lcd.setCursor(0,0);
    M5.Lcd.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

  //ESP-NOWでデータを送信するための関数を定義している。
  //上で定義しているControlDataに値をセットしてesp_now_send()関数に
  //渡してあげることでESP-NOWデータを送信することができる。
  void sendControlData(){
    ControlData data = {
      .x_direction = 1,
      .y_direction = 2
    };

    esp_now_send(mac_addr, (uint8_t*)&data, sizeof(data));

  }


void setup() {
  M5.begin();
  M5.Display.setTextSize(2.0);
  M5.Display.setTextColor(WHITE);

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
    return;
  }

  //送信先を登録
  //targetAddressには送信先のMAC Addressが格納されていて、この値をpeerInfoにコピーしている。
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

  //X軸方向のアナログ値を読み取る
  X_POS = map(analogRead(X_Pin), -1023, 1023, -255, 255);
  //Y軸方向のアナログ値を読み取る
  Y_POS = map(analogRead(Y_Pin), -1023, 1023, -255, 255);

  data[0] = lowByte(X_POS);
  data[1] = highByte(X_POS);
  data[2] = lowByte(Y_POS);
  data[3] = highByte(Y_POS);

  esp_err_t result = esp_now_send(mac_addr, (uint8_t *) &data, sizeof(data));

  if (result == ESP_OK) {
    Serial.println("Sent with success");
  } else {
    Serial.println("Error sending the data");
  }

  delay(100);
}