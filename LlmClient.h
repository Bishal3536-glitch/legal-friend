#include <curl/curl.h>
#include <string>
#include <nlohmann/json.hpp>

class LlmClient {
public:
    static std::string analyze(const std::string& contract_text) {
        CURL* curl = curl_easy_init();
        std::string response_string;
        
        if(curl) {
            nlohmann::json payload = {
                {"model", "gpt-4"},
                {"messages", {
                    {{"role", "system"}, {"content", "You are a legal analyst. Extract risks and pros. Return JSON."}},
                    {{"role", "user"}, {"content", contract_text}}
                }}
            };
            std::string data = payload.dump();

            struct curl_slist *headers = NULL;
            headers = curl_slist_append(headers, "Content-Type: application/json");
            headers = curl_slist_append(headers, "Authorization: Bearer AIzaSyA4hhFZrKFvjx7sXxstQruXFLQP-E9paF8");

            curl_easy_setopt(curl, CURLOPT_URL, "https://generativelanguage.googleapis.com/v1beta/models/gemini-flash-latest:generateContent");
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data.c_str());
            
            // Callback to capture response
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](void* contents, size_t size, size_t nmemb, void* userp) {
                ((std::string*)userp)->append((char*)contents, size * nmemb);
                return size * nmemb;
            });
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_string);

            curl_easy_perform(curl);
            curl_easy_cleanup(curl);
        }
        return response_string;
    }
};
