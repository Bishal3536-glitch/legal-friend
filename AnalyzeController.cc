#include "AnalyzeController.h"
#include <drogon/HttpAppFramework.h>
#include <json/json.h>
#include <iostream>
#include <fstream>  // <--- FIXED: Added for ifstream
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <string>
#include <array>
#include <cctype>   // <--- FIXED: Added for isalnum/isspace

void AnalyzeController::analyze(const HttpRequestPtr &req,
                                std::function<void(const HttpResponsePtr &)> &&callback) {
    MultiPartParser fileUpload;
    if (fileUpload.parse(req) != 0 || fileUpload.getFiles().empty()) {
        callback(HttpResponse::newNotFoundResponse());
        return;
    }

    auto &file = fileUpload.getFiles()[0];
    
    // 1. Save uploaded PDF to a temporary file
    std::string tempPdf = "/tmp/uploaded_contract.pdf";
    std::string tempTxt = "/tmp/extracted_text.txt";
    file.saveAs(tempPdf);

    // 2. Extract plain text using Linux pdftotext
    std::string convertCmd = "pdftotext " + tempPdf + " " + tempTxt;
    system(convertCmd.c_str());

    // 3. Read the extracted text into a string
    std::string cleanLegalText;
    std::ifstream ifs(tempTxt);
    if (ifs.is_open()) {
        std::string line;
        while (std::getline(ifs, line)) {
            cleanLegalText += line + " ";
            if (cleanLegalText.length() > 2000) break; // Limit size for shell command
        }
        ifs.close();
    }

    // Fallback to raw if extraction was empty
    if (cleanLegalText.empty()) {
        cleanLegalText = std::string(file.fileContent()).substr(0, 1500);
    }

    // 4. Sanitize for the shell
    std::string sanitizedText = "";
    for (char c : cleanLegalText) {
        if (std::isalnum(c) || std::isspace(c)) sanitizedText += c;
        else if (c == '.' || c == ',' || c == '-') sanitizedText += c;
        else sanitizedText += ' ';
    }

    const char* env_key = std::getenv("LLM_API_KEY");
    std::string apiKey = env_key ? env_key : "";

    // 5. Final Prompt & Curl (v1beta format from your Quickstart)
    std::string finalPrompt = "Analyze this legal text. Return ONLY JSON with 'risk_score' and 'negotiation_tips'. "
                           "the risk_score must be between 1-100 and only integers. use easy language for negotiation tips"
                          "In 'negotiation_tips', provide a bulleted list. "
                          "Start critical high-risk points with the word 'CRITICAL:' and normal suggestions with 'Note:' .Go to the next line after every point finishes. "
                          "Text: " + sanitizedText;
    std::string cmd = "curl -s -X POST \"https://generativelanguage.googleapis.com/v1beta/models/gemini-flash-latest:generateContent\""
                      " -H \"Content-Type: application/json\""
                      " -H \"X-goog-api-key: " + apiKey + "\""
                      " -d \"{\\\"contents\\\": [{\\\"parts\\\":[{\\\"text\\\": \\\"" + finalPrompt + "\\\"}]}]}\"";

    std::cout << "Executing Shell Curl..." << std::endl;

    // 6. Execute and Capture
    std::string result;
    std::array<char, 128> buffer;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    
    if (pipe) {
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }
    }

    std::cout << "Raw AI Response: " << result << std::endl;
    // After extracting cleanLegalText
std::string sessionId = "user_1"; // In a real app, this would be a unique UUID
std::string sessionPath = "/tmp/" + sessionId + ".txt";

std::ofstream sessionFile(sessionPath);
if (sessionFile.is_open()) {
    sessionFile << cleanLegalText;
    sessionFile.close();
}

    // 7. Extract JSON and Callback
    auto res = HttpResponse::newHttpResponse();
    size_t start = result.find("{");
    size_t end = result.rfind("}");
    
    if (start != std::string::npos && end != std::string::npos) {
        std::string aiResponse = result.substr(start, end - start + 1);
        
        // Clean inner Gemini JSON if necessary
        try {
            Json::Value geminiRaw;
            Json::Reader reader;
            if (reader.parse(aiResponse, geminiRaw)) {
                if (geminiRaw.isMember("candidates")) {
                    std::string innerText = geminiRaw["candidates"][0]["content"]["parts"][0]["text"].asString();
                    size_t innerStart = innerText.find("{");
                    size_t innerEnd = innerText.rfind("}");
                    if (innerStart != std::string::npos && innerEnd != std::string::npos) {
                        aiResponse = innerText.substr(innerStart, innerEnd - innerStart + 1);
                    }
                }
            }
        } catch (...) {}

        res->setBody(aiResponse);
    } else {
        res->setBody("{\"risk_score\": \"Error\", \"negotiation_tips\": \"Check file format.\"}");
    }
    
    res->setContentTypeCode(CT_APPLICATION_JSON);
    callback(res);
}

void AnalyzeController::chat(const HttpRequestPtr &req,
                             std::function<void(const HttpResponsePtr &)> &&callback) {
    auto json = req->getJsonObject();
    if (!json) {
        auto res = HttpResponse::newHttpResponse();
        res->setBody("{\"answer\": \"Invalid JSON request\"}");
        callback(res);
        return;
    }

    std::string userQuery = (*json)["question"].asString();
    
    // 1. Retrieve the document context we saved earlier
    std::string context;
    std::ifstream sessionFile("/tmp/db_context.txt"); // Matches your analyze save path
    if (sessionFile.is_open()) {
        std::string line;
        while (std::getline(sessionFile, line)) context += line + " ";
        sessionFile.close();
    }

    const char* env_key = std::getenv("LLM_API_KEY");
    std::string apiKey = env_key ? env_key : "";
    
    // 2. Build the prompt (limit context size to avoid shell errors)
    std::string prompt = "Context: " + context.substr(0, 1500) + ". Question: " + userQuery + ". Give short answears in between one to three lines , give answears to the point , no extra explaination required.";
    
    // Sanitize for shell
    std::string sanitizedPrompt = "";
    for (char c : prompt) {
        if (std::isalnum(c) || std::isspace(c)) sanitizedPrompt += c;
        else sanitizedPrompt += ' ';
    }

    // 3. Execute CURL
    std::string cmd = "curl -s -X POST \"https://generativelanguage.googleapis.com/v1beta/models/gemini-flash-latest:generateContent\" "
                      "-H \"Content-Type: application/json\" "
                      "-H \"X-goog-api-key: " + apiKey + "\" "
                      "-d \"{\\\"contents\\\": [{\\\"parts\\\":[{\\\"text\\\": \\\"" + sanitizedPrompt + "\\\"}]}]}\"";

    std::string result;
    std::array<char, 128> buffer;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (pipe) {
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }
    }

    // --- THE CRITICAL STEP ---
    auto res = HttpResponse::newHttpResponse();
    res->setContentTypeCode(CT_APPLICATION_JSON);
    
    if (result.empty()) {
        res->setBody("{\"answer\": \"Error: No response from Gemini.\"}");
    } else {
        res->setBody(result); // Send the Gemini JSON string directly to browser
    }
    
    callback(res); // This actually sends the data back to app.js
}
