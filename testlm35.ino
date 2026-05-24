void setup() {

    Serial.begin(115200);

    analogSetAttenuation(
        ADC_11db
    );
}

void loop() {

    int adc = analogRead(34);

    float voltage =

        adc *

        (3.3 / 4095.0);

    Serial.print("ADC = ");
    Serial.println(adc);

    Serial.print("VOLT = ");
    Serial.println(voltage);

    delay(1000);
}