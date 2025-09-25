#include <SPI.h>
#include <MFRC522.h>

#define RST_PIN 5  // Configurable, see typical pin layout above
#define SS_PIN 12  // Configurable, see typical pin layout above

MFRC522 mfrc522(SS_PIN, RST_PIN); // Create MFRC522 instance.

byte buffer[18];
byte block;
byte copiedBlocks[64][16];
char choice;
MFRC522::StatusCode status;
MFRC522::MIFARE_Key key;

// Number of known keys (hard-coded)
#define NR_KNOWN_KEYS 8
// Known keys, see: https://code.google.com/p/mfcuk/wiki/MifareClassicDefaultKeys
byte knownKeys[NR_KNOWN_KEYS][MFRC522::MF_KEY_SIZE] = {
    {0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, // FF FF FF FF FF FF = factory default
    {0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5}, // A0 A1 A2 A3 A4 A5
    {0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5}, // B0 B1 B2 B3 B4 B5
    {0x4d, 0x3a, 0x99, 0xc3, 0x51, 0xdd}, // 4D 3A 99 C3 51 DD
    {0x1a, 0x98, 0x2c, 0x7e, 0x45, 0x9a}, // 1A 98 2C 7E 45 9A
    {0xd3, 0xf7, 0xd3, 0xf7, 0xd3, 0xf7}, // D3 F7 D3 F7 D3 F7
    {0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff}, // AA BB CC DD EE FF
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}  // 00 00 00 00 00 00
};

/*
 * Initialize.
 */
void setup() {
    Serial.begin(9600); // Initialize serial communications with the PC
    while (!Serial);    // Do nothing if no serial port is opened
    SPI.begin();        // Init SPI bus
    mfrc522.PCD_Init(); // Init MFRC522 card
    for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;
    
    printMenu();
}

void printMenu() {
    Serial.println("Select option:");
    Serial.println("1. Read card to buffer");
    Serial.println("2. Dump data from buffer");
    Serial.println("3. Copy buffer to new card");
    Serial.println("4. Clone ultralight");
    Serial.println("5. Clone UID");
    Serial.println("6. Dump card to console");
}

/*
 * Main loop.
 */
void loop() {
    if (Serial.available()) {
        choice = Serial.read();
        // Ignore newline or carriage return
        if (choice == '\n' || choice == '\r') return;

        switch (choice) {
        case '1':
            Serial.println("Reading the card to buffer");
            readCardToBuffer();
            break;
        case '2':
            Serial.println("Dumping data from buffer");
            dumpCopiedBlocksToSerial();
            break;
        case '3':
            Serial.println("Copying buffer to the new card");
            writeToCard();
            break;
        case '4':
            cloneUltralight();
            break;
        case '5':
            cloneUID();
            break;
        case '6':
            dumpCardToSerial();
            break;
        }

        printMenu();
    }
}

void waitForCard() {
    Serial.println("[+]");
    Serial.println("Insert new card...");
    while (!mfrc522.PICC_IsNewCardPresent());
    while (!mfrc522.PICC_ReadCardSerial());
}

void cloneUID() {
    waitForCard();

    byte newUid[4];
    for (byte i = 0; i < 4; i++) {
        newUid[i] = mfrc522.uid.uidByte[i];
    }

    Serial.print(F("Card UID:"));
    dumpHex(newUid, 4);

    mfrc522.PICC_HaltA();
    delay(3000);

    waitForCard();
    if ( mfrc522.MIFARE_SetUid(newUid, (byte)4, true) ) {
        Serial.println(F("Wrote new UID to card."));
    } else {
        Serial.println(F("Failed to write UID."));
    }
    
    mfrc522.PICC_HaltA();
}

void dumpCardToSerial() {
    waitForCard();
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
}

void dumpHex(byte *buffer, byte size) {
  for (byte i = 0; i < size; i++) {
    if (buffer[i] < 0x10) Serial.print(" 0");
    else Serial.print(" ");
    Serial.print(buffer[i], HEX);
  }
  Serial.println();
}

void dumpASCII(byte *buffer, byte size) {
  for (byte i = 0; i < size; i++) {
    if (buffer[i] >= 32 && buffer[i] <= 126)
      Serial.write(buffer[i]);
    else
      Serial.print(".");
  }
}

/*
 * Try using the PICC (the tag/card) with the given key to access block 0 to 63.
 * On success, it will show the key details, and dump the block data on Serial.
 *
 * @return true when the given key worked, false otherwise.
 */

bool try_key(MFRC522::MIFARE_Key *key)
{
    bool result = false;

    for (byte block = 0; block < 64; block++)
    {

        // Serial.println(F("Authenticating using key A..."));
        status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, key, &(mfrc522.uid));
        if (status != MFRC522::STATUS_OK)
        {
            Serial.print(F("PCD_Authenticate() failed: "));
            Serial.println(mfrc522.GetStatusCodeName(status));
            return false;
        }

        // Read block
        byte byteCount = sizeof(buffer);
        status = mfrc522.MIFARE_Read(block, buffer, &byteCount);
        if (status != MFRC522::STATUS_OK)
        {
            Serial.print(F("MIFARE_Read() failed: "));
            Serial.println(mfrc522.GetStatusCodeName(status));
        }
        else
        {
            // Successful read
            result = true;
            Serial.print(F("Success with key:"));
            dumpHex((*key).keyByte, MFRC522::MF_KEY_SIZE);

            // Dump block data
            Serial.print(F("Block "));
            Serial.print(block);
            Serial.print(F(":"));
            dumpASCII(buffer, 16);
            Serial.println();

            for (int p = 0; p < 16; p++) //  Read the 16 bytes from the block
            {
                copiedBlocks[block][p] = buffer[p];
                Serial.print(copiedBlocks[block][p]);
                Serial.print(" ");
            }
        }
    }
    Serial.println();

    mfrc522.PICC_HaltA();      // Halt PICC
    mfrc522.PCD_StopCrypto1(); // Stop encryption on PCD
    return result;
}

void dumpCopiedBlocksToSerial() {
    for (int block = 4; block <= 62; block++) {
        if (block % 4 == 3) continue; // Skip sector trailer

        Serial.print(F("Writing data into block "));
        Serial.print(block);
        Serial.println("\n");

        for (int j = 0; j < 16; j++)
        {
            Serial.print(copiedBlocks[block][j]);
            Serial.print(" ");
        }
        Serial.println("\n");
    }
}

void writeToCard() {

    waitForCard();

    // Show some details of the PICC (that is: the tag/card)
    Serial.print(F("Card UID:"));
    dumpHex(mfrc522.uid.uidByte, mfrc522.uid.size);

    Serial.print(F("PICC type: "));
    MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
    Serial.println(mfrc522.PICC_GetTypeName(piccType));

    for (byte i = 0; i < 6; i++) {
        key.keyByte[i] = 0xFF;
    }

    // Copy blocks 4 to 62, skipping sector trailers (i.e., every 4th block)
    for (int block = 4; block <= 62; block++) {
        if (block % 4 == 3) continue; // Skip sector trailer

        // Authenticate using key A
        Serial.println(F("Authenticating using key A..."));
        status = (MFRC522::StatusCode)mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(mfrc522.uid));
        if (status != MFRC522::STATUS_OK)
        {
            Serial.print(F("PCD_Authenticate() failed: "));
            Serial.println(mfrc522.GetStatusCodeName(status));
            return;
        }

        // Authenticate using key B
        Serial.println(F("Authenticating again using key B..."));
        status = (MFRC522::StatusCode)mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_B, block, &key, &(mfrc522.uid));
        if (status != MFRC522::STATUS_OK)
        {
            Serial.print(F("PCD_Authenticate() failed: "));
            Serial.println(mfrc522.GetStatusCodeName(status));
            return;
        }

        // Write data to the block
        Serial.print(F("Writing data into block "));
        Serial.print(block);
        Serial.println("\n");

        dumpHex(copiedBlocks[block], 16);

        status = (MFRC522::StatusCode)mfrc522.MIFARE_Write(block, copiedBlocks[block], 16);
        if (status != MFRC522::STATUS_OK)
        {
            Serial.print(F("MIFARE_Write() failed: "));
            Serial.println(mfrc522.GetStatusCodeName(status));
        }

        Serial.println("\n");
    }
    mfrc522.PICC_HaltA();      // Halt PICC
    mfrc522.PCD_StopCrypto1(); // Stop encryption on PCD
}

void cloneUltralight() {
    byte dataDump[48]; // 12 pages * 4 bytes (pages 4–15)

    waitForCard();

    // READ pages 4–15 into dataDump
    for (byte page = 4; page <= 15; page++) {
        byte buffer[18]; // Must be large enough to receive full response
        byte size = sizeof(buffer);
        MFRC522::StatusCode status = mfrc522.MIFARE_Read(page, buffer, &size);
        if (status == MFRC522::STATUS_OK) {
            memcpy(&dataDump[(page - 4) * 4], buffer, 4);
            Serial.print("Read Page "); Serial.print(page); Serial.print(": ");
            dumpHex(buffer, 4);
        } else {
            Serial.print("Read failed at page "); Serial.println(page);
        }
    }

    mfrc522.PICC_HaltA();
    delay(1000);

    waitForCard(); // wait for writable target card

    // WRITE dataDump to new card
    for (byte page = 4; page <= 15; page++) {
        byte buffer[4];
        memcpy(buffer, &dataDump[(page - 4) * 4], 4);
        MFRC522::StatusCode status = mfrc522.MIFARE_Ultralight_Write(page, buffer, 4);
        if (status == MFRC522::STATUS_OK) {
            Serial.print("Wrote Page "); Serial.println(page);
        } else {
            Serial.print("Failed to write page "); Serial.println(page);
        }
        delay(50);
    }

    mfrc522.PICC_HaltA();
}

void readCardToBuffer() {

    waitForCard();

    // Show some details of the PICC (that is: the tag/card)
    Serial.print(F("Card UID:"));
    dumpHex(mfrc522.uid.uidByte, mfrc522.uid.size);

    Serial.print(F("PICC type: "));
    MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
    Serial.println(mfrc522.PICC_GetTypeName(piccType));

    // Try the known default keys
    MFRC522::MIFARE_Key key;
    for (byte k = 0; k < NR_KNOWN_KEYS; k++)
    {
        // Copy the known key into the MIFARE_Key structure
        for (byte i = 0; i < MFRC522::MF_KEY_SIZE; i++)
        {
            key.keyByte[i] = knownKeys[k][i];
        }
        // Try the key
        if (try_key(&key))
        {
            // Found and reported on the key and block,
            // no need to try other keys for this PICC
            break;
        }
    }
}
