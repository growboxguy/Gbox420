//GrowBoxGuy - http://sites.google.com/site/growboxguy/
//Sketch for testing: Piezo buzzer

//Pins
const int BuzzerOutPin = 2;      ///< Port connecting the + side of the buzzer, over a minimum 200ohm resistor
const int BuiltInLEDOutPin = 13; ///< LED feedback when a sound note is played

//Global constants - note frequencies (Hz)
const int Note_c = 261;
const int Note_d = 294;
const int Note_e = 329;
const int Note_f = 349;
const int Note_g = 391;
const int Note_gS = 415;
const int Note_a = 440;
const int Note_aS = 455;
const int Note_b = 466;
const int Note_cH = 523;
const int Note_cSH = 554;
const int Note_dH = 587;
const int Note_dSH = 622;
const int Note_eH = 659;
const int Note_fH = 698;
const int Note_fSH = 740;
const int Note_gH = 784;
const int Note_gSH = 830;
const int Note_aH = 880;

void setup()
{
  Serial.begin(115200);
  Serial.println(F("Sketch for testing: Piezo buzzer"));
  Serial.println(F("Setting up pins..."));
  pinMode(BuzzerOutPin, OUTPUT);
  pinMode(BuiltInLEDOutPin, OUTPUT);
}

void loop()
{
  Serial.println(F("Playing song..."));
  //Play first section
  firstSection();

  //Play second section
  secondSection();

  //Variant 1
  beep(Note_f, 250);
  beep(Note_gS, 500);
  beep(Note_f, 350);
  beep(Note_a, 125);
  beep(Note_cH, 500);
  beep(Note_a, 375);
  beep(Note_cH, 125);
  beep(Note_eH, 650);

  delay(500);

  //Repeat second section
  secondSection();

  //Variant 2
  beep(Note_f, 250);
  beep(Note_gS, 500);
  beep(Note_f, 375);
  beep(Note_cH, 125);
  beep(Note_a, 500);
  beep(Note_f, 375);
  beep(Note_cH, 125);
  beep(Note_a, 650);

  Serial.println(F("Wait a minute before replaying the song..."));
  delay(60000);
}

void beep(int note, int duration)
{
  tone(BuzzerOutPin, note, duration); //Play tone on BuzzerOutPin
  digitalWrite(BuiltInLEDOutPin, HIGH);
  delay(duration);
  digitalWrite(BuiltInLEDOutPin, LOW);
  noTone(BuzzerOutPin); //Stop tone on BuzzerOutPin
  delay(50);
}

void firstSection()
{
  beep(Note_a, 500);
  beep(Note_a, 500);
  beep(Note_a, 500);
  beep(Note_f, 350);
  beep(Note_cH, 150);
  beep(Note_a, 500);
  beep(Note_f, 350);
  beep(Note_cH, 150);
  beep(Note_a, 650);

  delay(500);

  beep(Note_eH, 500);
  beep(Note_eH, 500);
  beep(Note_eH, 500);
  beep(Note_fH, 350);
  beep(Note_cH, 150);
  beep(Note_gS, 500);
  beep(Note_f, 350);
  beep(Note_cH, 150);
  beep(Note_a, 650);

  delay(500);
}

void secondSection()
{
  beep(Note_aH, 500);
  beep(Note_a, 300);
  beep(Note_a, 150);
  beep(Note_aH, 500);
  beep(Note_gSH, 325);
  beep(Note_gH, 175);
  beep(Note_fSH, 125);
  beep(Note_fH, 125);
  beep(Note_fSH, 250);

  delay(325);

  beep(Note_aS, 250);
  beep(Note_dSH, 500);
  beep(Note_dH, 325);
  beep(Note_cSH, 175);
  beep(Note_cH, 125);
  beep(Note_b, 125);
  beep(Note_cH, 250);

  delay(350);
}
