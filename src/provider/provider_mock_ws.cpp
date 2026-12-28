// Stub: provider for the mock WebSocket data source.
// Reads the data source URL from env var DATA_SOURCE_URL (runtime switchable,
// plan decision Q5), with default ws://127.0.0.1:8765.
// No connection logic yet (task 08 demo wiring is later).

#include <cstdlib>

static const char* kDefaultDataSourceUrl = "ws://127.0.0.1:8765";

// Get the current data source URL: env var DATA_SOURCE_URL if set
// (and non-empty), otherwise the default.
const char* provider_mock_ws_data_source_url(void) {
    const char* url = std::getenv("DATA_SOURCE_URL");
    if (url != nullptr && url[0] != '\0') {
        return url;
    }
    return kDefaultDataSourceUrl;
}
