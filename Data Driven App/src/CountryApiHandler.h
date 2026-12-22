#pragma once

#include "ofMain.h"
#include "CountryData.h"

class CountryApiHandler {
public:
    CountryData fetchCountry(const std::string& countryName);

private:
    const std::string baseUrl = "https://api.restcountries.com/countries/v5";

    // Loads api key from .env or the environment
    std::string loadApiKey() const;

    // Parses the raw JSON response into a CountryData struct
    CountryData parseResponse(const std::string& jsonBody);
};
