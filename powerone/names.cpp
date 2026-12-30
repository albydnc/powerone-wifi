#include "names.h"

namespace names {

const char* globalState(uint8_t code) {
  switch (code) {
    case 0: return "Sending parameters";
    case 1: return "Wait sun/grid";
    case 2: return "Checking grid";
    case 3: return "Measuring Riso";
    case 4: return "DC/DC start";
    case 5: return "Inverter start";
    case 6: return "Run";
    case 7: return "Recovery";
    case 8: return "Pause";
    case 9: return "Ground fault";
    case 10: return "OTH fault";
    case 11: return "Address setting";
    case 12: return "Self test";
    case 13: return "Self test fail";
    case 14: return "Sensor test + Riso";
    case 15: return "Leak fault";
    case 16: return "Manual reset wait";
    case 17: return "Internal error E026";
    case 18: return "Internal error E027";
    case 19: return "Internal error E028";
    case 20: return "Internal error E029";
    case 21: return "Internal error E030";
    case 22: return "Sending wind table";
    case 23: return "Wind table failed";
    case 24: return "UTH fault";
    case 25: return "Remote off";
    case 26: return "Interlock fail";
    case 27: return "Executing autotest";
    case 30: return "Waiting sun";
    case 31: return "Temperature fault";
    case 32: return "Fan stuck";
    case 33: return "Internal comm fault";
    case 34: return "Slave insertion";
    case 35: return "DC switch open";
    case 36: return "Transfer switch open";
    case 37: return "Master exclusion";
    case 38: return "Auto exclusion";
    case 98: return "Erasing internal EEPROM";
    case 99: return "Erasing external EEPROM";
    case 100: return "Counting EEPROM";
    case 101: return "Freeze";
    default: return "Unknown state";
  }
}

const char* inverterState(uint8_t code) {
  switch (code) {
    case 0: return "Stand by";
    case 1: return "Checking grid";
    case 2: return "Run";
    case 3: return "Bulk OV";
    case 4: return "Output OC";
    case 5: return "IGBT sat";
    case 6: return "Bulk UV";
    case 7: return "Degauss error";
    case 8: return "No parameters";
    case 9: return "Bulk low";
    case 10: return "Grid OV";
    case 11: return "Communication error";
    case 12: return "Degaussing";
    case 13: return "Starting";
    case 14: return "Bulk cap fail";
    case 15: return "Leak fail";
    case 16: return "DC/DC fail";
    case 17: return "Ileak sensor fail";
    case 18: return "Self test: relay inverter";
    case 19: return "Self test: wait sensor";
    case 20: return "Self test: relay DC/DC";
    case 21: return "Self test: inverter relay fail";
    case 22: return "Self test timeout";
    case 23: return "Self test: DC/DC relay fail";
    case 24: return "Self test 1";
    case 25: return "Waiting self test start";
    case 26: return "DC injection";
    case 27: return "Self test 2";
    case 28: return "Self test 3";
    case 29: return "Self test 4";
    case 30:
    case 31: return "Internal error";
    case 40: return "Forbidden state";
    case 41: return "Input UC";
    case 42: return "Zero power";
    case 43: return "Grid not present";
    case 44: return "Waiting start";
    case 45: return "MPPT";
    case 46: return "Grid fail";
    case 47: return "Input OC";
    default: return "Unknown state";
  }
}

const char* dcdcState(uint8_t code) {
  switch (code) {
    case 0: return "DC/DC off";
    case 1: return "Ramp start";
    case 2: return "MPPT";
    case 4: return "Input OC";
    case 5: return "Input UV";
    case 6: return "Input OV";
    case 7: return "Input low";
    case 8: return "No parameters";
    case 9: return "Bulk OV";
    case 10: return "Communication error";
    case 11: return "Ramp fail";
    case 12: return "Internal error";
    case 13: return "Input mode error";
    case 14: return "Ground fault";
    case 15: return "Inverter fail";
    case 16: return "DC/DC IGBT sat";
    case 17: return "DC/DC Ileak fail";
    case 18: return "DC/DC grid fail";
    case 19: return "DC/DC comm error";
    default: return "Unknown state";
  }
}

const char* alarm(uint8_t code) {
  switch (code) {
    case 0: return "No alarm";
    case 1:
    case 5: return "Sun low";
    case 2: return "Input OC";
    case 3: return "Input UV";
    case 4: return "Input OV";
    case 6: return "No parameters";
    case 7: return "Bulk OV";
    case 8: return "Comm error";
    case 9: return "Output OC";
    case 10: return "IGBT sat";
    case 11: return "Bulk UV";
    case 12: return "Internal error";
    case 13: return "Grid fail";
    case 14: return "Bulk low";
    case 15: return "Ramp fail";
    case 16: return "DC/DC fail";
    case 17: return "Wrong mode";
    case 18:
    case 23: return "Ground fault";
    case 19: return "Over temperature";
    case 20: return "Bulk cap fail";
    case 21: return "Inverter fail";
    case 22: return "Start timeout";
    case 24: return "Degauss error";
    case 25: return "Ileak sensor fail";
    case 26: return "DC/DC fail";
    case 27: return "Self test error 1";
    case 28: return "Self test error 2";
    case 29: return "Self test error 3";
    case 30: return "Self test error 4";
    case 31: return "DC injection error";
    case 32: return "Grid OV";
    case 33: return "Grid UV";
    case 34: return "Grid OF";
    case 35: return "Grid UF";
    case 36: return "Z grid high";
    case 37: return "Internal error";
    case 38: return "Riso low";
    case 39: return "Vref error";
    case 40: return "Error meas V";
    case 41: return "Error meas F";
    case 42: return "Error meas Z";
    case 43: return "Error meas Ileak";
    case 44: return "Error read V";
    case 45: return "Error read I";
    case 46: return "Table fail";
    case 47: return "Fan fail";
    case 48: return "UTH";
    case 49: return "Interlock fail";
    case 50: return "Remote off";
    case 51: return "Vout avg error";
    case 52: return "Battery low";
    case 53: return "Clock fail";
    case 54: return "Input UC";
    case 55: return "Zero power";
    case 56: return "Fan stuck";
    case 57: return "DC switch open";
    case 58: return "Transfer switch open";
    case 59: return "AC switch open";
    case 60: return "Bulk UV";
    case 61: return "Auto exclusion";
    case 62: return "Grid df/dt";
    case 63: return "Den switch open";
    case 64: return "Jbox fail";
    default: return "Unknown alarm";
  }
}

const char* model(char versionPart1) {
  switch (versionPart1) {
    case 'i': return "Aurora 2 kW indoor";
    case 'o': return "Aurora 2 kW outdoor";
    case 'I': return "Aurora 3.6 kW indoor";
    case 'O': return "Aurora 3.0-3.6 kW outdoor";
    case '5': return "Aurora 5.0 kW outdoor";
    case '6': return "Aurora 6 kW outdoor";
    case 'P': return "3-phase interface (3G74)";
    case 'C': return "Aurora 50 kW module";
    case '4': return "Aurora 4.2 kW";
    case '3': return "Aurora 3.6 kW";
    case '2': return "Aurora 3.3 kW";
    case '1': return "Aurora 3.0 kW";
    case 'D': return "Aurora 12.0 kW";
    case 'X': return "Aurora 10.0 kW";
    default: return "";
  }
}

}  // namespace names
