#include "CountryApiHandler.h"
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
    // It helps to remove leading and trailing whitespace from the user input
    std::string trimWhitespace(const std::string& text) {
        std::size_t start = 0;
        while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
            ++start;
        }

        std::size_t end = text.size();
        while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
            --end;
        }

        return text.substr(start, end - start);
    }

    // This is a simple implementation and may not cover all edge cases.
    std::string urlEncode(const std::string& value) {
        std::ostringstream encoded;
        encoded << std::uppercase << std::hex;

        for (unsigned char c : value) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                encoded << c;
            } else {
                encoded << '%' << std::setw(2) << std::setfill('0') << static_cast<int>(c);
            }
        }

        return encoded.str();
    }
}

CountryData CountryApiHandler::fetchCountry(const std::string& countryName) {
    CountryData result;
    std::string trimmedName = trimWhitespace(countryName);

    if (trimmedName.empty()) {
        result.errorMessage = "Please enter a country name.";
        return result;
    }

    std::string apiKey = loadApiKey();
    if (apiKey.empty() || apiKey == "YOUR_API_KEY_HERE") {
        result.errorMessage = "Please set RESTCOUNTRIES_API_KEY in your .env file.";
        return result;
    }

    std::string requestUrl = baseUrl + "?q=" + urlEncode(trimmedName)
        + "&api-key=" + urlEncode(apiKey);

    ofHttpResponse response = ofLoadURL(requestUrl);

    if (response.status == 200) {
        return parseResponse(response.data.getText());
    }

    if (response.status == 401 || response.status == 403) {
        result.errorMessage = "Invalid API key. Check RESTCOUNTRIES_API_KEY in .env.";
        return result;
    }

    if (response.status == 404) {
        result.errorMessage = "Country not found: \"" + trimmedName + "\".";
        return result;
    }

    // Handle network failures (status <= 0) or unexpected HTTP error codes
    result.errorMessage = "API error (status " + std::to_string(response.status) + ")";
    if (!response.error.empty()) {
        result.errorMessage += ": " + response.error;
    }
    return result;
}

std::string CountryApiHandler::loadApiKey() const {
    const std::string targetKey = "RESTCOUNTRIES_API_KEY";
    const std::string envPaths[] = { ".env", "../.env" };

    for (const std::string& path : envPaths) {
        std::ifstream file(path);
        if (!file.is_open()) {
            continue;
        }

        std::string line;
        while (std::getline(file, line)) {
            std::string cleanLine = trimWhitespace(line);
            if (cleanLine.empty() || cleanLine[0] == '#') {
                continue;
            }

            std::size_t equalsPos = cleanLine.find('=');
            if (equalsPos == std::string::npos) {
                continue;
            }

            std::string key = trimWhitespace(cleanLine.substr(0, equalsPos));
            if (key != targetKey) {
                continue;
            }

            std::string value = trimWhitespace(cleanLine.substr(equalsPos + 1));
            // Strip optional surrounding single or double quotes
            if (value.size() >= 2 &&
                ((value.front() == '"' && value.back() == '"') ||
                 (value.front() == '\'' && value.back() == '\''))) {
                value = value.substr(1, value.size() - 2);
            }
            return value;
        }
    }

    // Fallback to OS environment variable if .env is not present
    if (const char* envValue = std::getenv(targetKey.c_str())) {
        return trimWhitespace(envValue);
    }

    return "";
}

CountryData CountryApiHandler::parseResponse(const std::string& jsonBody) {
    CountryData result;

    try {
        ofJson parsedJson = ofJson::parse(jsonBody);

        // Surface any API-level error message returned in the JSON envelope
        if (parsedJson.is_object() && parsedJson.contains("errors")
            && parsedJson["errors"].is_array() && !parsedJson["errors"].empty()) {
            const ofJson& firstError = parsedJson["errors"][0];
            if (firstError.contains("message") && firstError["message"].is_string()) {
                result.errorMessage = firstError["message"].get<std::string>();
                return result;
            }
        }

        if (!parsedJson.is_object() || !parsedJson.contains("data")
            || !parsedJson["data"].contains("objects")
            || !parsedJson["data"]["objects"].is_array()) {
            result.errorMessage = "Unexpected API response format.";
            return result;
        }

        const ofJson& objects = parsedJson["data"]["objects"];
        if (objects.empty()) {
            result.errorMessage = "Country not found.";
            return result;
        }

        const ofJson& country = objects[0];

        if (country.contains("names") && country["names"].contains("common")
            && country["names"]["common"].is_string()) {
            result.countryName = country["names"]["common"].get<std::string>();
        }

        if (country.contains("capitals") && country["capitals"].is_array()
            && !country["capitals"].empty()
            && country["capitals"][0].contains("name")
            && country["capitals"][0]["name"].is_string()) {
            result.capitalCity = country["capitals"][0]["name"].get<std::string>();
        }

        if (country.contains("population") && country["population"].is_number()) {
            result.population = country["population"].get<long long>();
        }

        if (country.contains("flag") && country["flag"].contains("url_png")
            && country["flag"]["url_png"].is_string()) {
            result.flagUrl = country["flag"]["url_png"].get<std::string>();
        }

        // In v5, currencies is an array of objects: [{ "code": "CAD", "name": "Canadian dollar" }]
        if (country.contains("currencies") && country["currencies"].is_array()
            && !country["currencies"].empty()) {
            const ofJson& firstCurrency = country["currencies"][0];
            if (firstCurrency.contains("code") && firstCurrency["code"].is_string()) {
                result.currencyCode = firstCurrency["code"].get<std::string>();
            }
            if (firstCurrency.contains("name") && firstCurrency["name"].is_string()) {
                result.currencyName = firstCurrency["name"].get<std::string>();
            }
        }

        result.isValid = !result.countryName.empty();
        if (!result.isValid) {
            result.errorMessage = "Country data was incomplete.";
        }
    } catch (const std::exception& e) {
        result.isValid = false;
        result.errorMessage = std::string("Failed to parse JSON: ") + e.what();
    }

    return result;
}
