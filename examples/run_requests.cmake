# Feeds data/requests.jsonl to `sillage-cli serve --stdio` and fails if any answer is an error.
execute_process(COMMAND "${CLI}" serve --stdio --dataset "${DATA}/photos.json"
                INPUT_FILE "${DATA}/requests.jsonl" OUTPUT_VARIABLE answers RESULT_VARIABLE code)
message("${answers}")
if(NOT code EQUAL 0 OR answers MATCHES "\"ok\":false")
    message(FATAL_ERROR "a request of requests.jsonl failed")
endif()
