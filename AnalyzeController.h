#pragma once
#include <drogon/HttpController.h>

using namespace drogon;

class AnalyzeController : public drogon::HttpController<AnalyzeController> {
  public:
    METHOD_LIST_BEGIN
    // This maps the "Analyze with AI" button to this C++ function
    ADD_METHOD_TO(AnalyzeController::analyze, "/analyze", Post);
    METHOD_LIST_END

    void analyze(const HttpRequestPtr &req,
                 std::function<void(const HttpResponsePtr &)> &&callback);
};
