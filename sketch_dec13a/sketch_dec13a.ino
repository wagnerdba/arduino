
#include <Arduino.h>

#define GPS_RX 12  // D7
#define GPS_TX 11  // D6

HardwareSerial &GPS = Serial1;

const uint32_t velocidades[] = {
  9600, 38400, 115200, 57600, 19200, 230400
};

const uint8_t MON_VER[] = {
  0xB5, 0x62, 0x0A, 0x04,
  0x00, 0x00, 0x0E, 0x34
};

uint8_t frame[1024];
size_t pos = 0;

char nmea[160];
size_t nmeaPos = 0;

uint32_t bytesRecebidos = 0;
uint32_t nmeaValidas = 0;
uint32_t ubxValidas = 0;

bool encontrouVersao = false;

void processarNMEA(uint8_t b) {
  if (b == '$') {
    nmeaPos = 0;
    nmea[nmeaPos++] = '$';
    return;
  }

  if (nmeaPos == 0) return;
  if (b == '\r') return;

  if (b == '\n') {
    nmea[nmeaPos] = '\0';

    char *asterisco = strchr(nmea, '*');

    if (asterisco && strlen(asterisco) == 3 &&
        isxdigit(asterisco[1]) &&
        isxdigit(asterisco[2])) {

      uint8_t checksum = 0;

      for (char *p = nmea + 1; p < asterisco; p++)
        checksum ^= *p;

      if (checksum == strtoul(asterisco + 1, NULL, 16))
        nmeaValidas++;
    }

    nmeaPos = 0;
    return;
  }

  if (nmeaPos < sizeof(nmea) - 1 &&
      b >= 32 && b <= 126)
    nmea[nmeaPos++] = b;
  else
    nmeaPos = 0;
}

void processarUBX(uint8_t b) {
  if (pos == 0 && b != 0xB5) return;

  if (pos == 1 && b != 0x62) {
    pos = (b == 0xB5) ? 1 : 0;
    return;
  }

  frame[pos++] = b;

  if (pos < 6) return;

  uint16_t tamanho = frame[4] |
                     (uint16_t(frame[5]) << 8);

  if (tamanho > sizeof(frame) - 8) {
    pos = 0;
    return;
  }

  if (pos < tamanho + 8) return;

  uint8_t ckA = 0;
  uint8_t ckB = 0;

  for (size_t i = 2; i < tamanho + 6; i++) {
    ckA += frame[i];
    ckB += ckA;
  }

  if (ckA == frame[tamanho + 6] &&
      ckB == frame[tamanho + 7]) {

    ubxValidas++;

    Serial.printf(
      "UBX valida: classe=%02X ID=%02X payload=%u\n",
      frame[2], frame[3], tamanho
    );

    if (frame[2] == 0x0A &&
        frame[3] == 0x04 &&
        tamanho >= 40) {

      encontrouVersao = true;

      Serial.println("\n===== IDENTIFICACAO GNSS =====");

      Serial.printf("Software: %.30s\n",
                    (char *)(frame + 6));

      Serial.printf("Hardware: %.10s\n",
                    (char *)(frame + 36));

      for (size_t i = 40; i + 30 <= tamanho; i += 30) {
        Serial.printf("%.30s\n",
                      (char *)(frame + 6 + i));
      }

      Serial.println("==============================");
    }
  }

  pos = 0;
}

void testarUART(uint32_t baud) {
  GPS.end();
  GPS.setRxBufferSize(4096);
  GPS.begin(baud, SERIAL_8N1, GPS_RX, GPS_TX);

  pos = 0;
  nmeaPos = 0;
  bytesRecebidos = 0;
  nmeaValidas = 0;
  ubxValidas = 0;

  Serial.printf("\nTestando UART: %lu baud\n",
                (unsigned long)baud);

  delay(150);

  while (GPS.available()) GPS.read();

  GPS.write(MON_VER, sizeof(MON_VER));

  uint32_t inicio = millis();
  bool repetiu = false;

  while (millis() - inicio < 5000) {

    if (!repetiu && millis() - inicio >= 2000) {
      GPS.write(MON_VER, sizeof(MON_VER));
      repetiu = true;
    }

    while (GPS.available()) {
      uint8_t b = GPS.read();

      bytesRecebidos++;
      processarNMEA(b);
      processarUBX(b);
    }

    delay(1);
  }

  Serial.printf("Bytes recebidos: %lu\n",
                (unsigned long)bytesRecebidos);

  Serial.printf("NMEA validas: %lu\n",
                (unsigned long)nmeaValidas);

  Serial.printf("UBX validas: %lu\n",
                (unsigned long)ubxValidas);
}

void setup() {
  Serial.begin(115200);
  delay(3000);

  Serial.println("\n================================");
  Serial.println(" DIAGNOSTICO UBX - NEO-M9N");
  Serial.println(" WAGNER PIRES - 2026");
  Serial.println("================================");

  for (uint32_t baud : velocidades) {
    testarUART(baud);

    if (encontrouVersao) {
      Serial.printf("\nCOMUNICACAO UBX CONFIRMADA: %lu baud\n",
                    (unsigned long)baud);
      break;
    }
  }

  if (!encontrouVersao) {
    Serial.println("\nSEM RESPOSTA UBX-MON-VER");
    Serial.println("Verifique os resultados acima.");
  }

  Serial.println("\nDIAGNOSTICO FINALIZADO.");
}

void loop() {
  delay(1000);
}
