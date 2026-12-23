#pragma once

#include <string>

// Data model that represents a single country's facts or an error state
struct CountryData {
    std::string countryName = "";
    std::string capitalCity = "N/A";
    long long population = 0;
    std::string currencyName = "N/A";
    std::string currencyCode = "";
    std::string flagUrl = "";
    bool isValid = false;
    std::string errorMessage = "";
};
