# Compiler and flags
CC = gcc
CFLAGS = -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC

# Targets for each test

test_hash_map: tests/utils/test_hash_map.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/utils/test_hash_map tests/utils/test_hash_map.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_vec: tests/utils/test_vec.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/utils/test_vec tests/utils/test_vec.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_vec_cc: tests/utils/test_vec_cc.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/utils/test_vec_cc tests/utils/test_vec_cc.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_fst: tests/utils/test_fst.c src/utils/utils.c src/utils/fst.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/utils/test_fst tests/utils/test_fst.c src/utils/utils.c src/utils/fst.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_memory_alloc: tests/memory_alloc/test_memory_alloc.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/memory_alloc/test_memory_alloc tests/memory_alloc/test_memory_alloc.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_document_parse: tests/input/document_parse/test_document_parse.c src/input/document_parse/document_parse.c src/input/tokenize/tokenizer.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/input/document_parse/test_document_parse tests/input/document_parse/test_document_parse.c src/input/document_parse/document_parse.c src/input/tokenize/tokenizer.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_vec_arena: tests/utils/test_vec_arena.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/utils/test_vec_arena tests/utils/test_vec_arena.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_whitespace_tokenizer: tests/input/tokenize/test_whitespace_tokenizer.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/input/tokenize/test_whitespace_tokenizer tests/input/tokenize/test_whitespace_tokenizer.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_standard_filter: tests/input/filter/test_standard_filter.c src/input/filter/standard_filter.c src/input/filter/filter.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/input/filter/test_standard_filter tests/input/filter/test_standard_filter.c src/input/filter/standard_filter.c src/input/filter/filter.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_vec_cc_sorted: tests/utils/test_vec_cc_sorted.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/utils/test_vec_cc_sorted tests/utils/test_vec_cc_sorted.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_term_accumulator: tests/index/accumulate/test_term_accumulator.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/segment/segment.c src/utils/utils.c src/utils/fst.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/index/accumulate/test_term_accumulator tests/index/accumulate/test_term_accumulator.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/segment/segment.c src/utils/utils.c src/utils/fst.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_segment: tests/index/test_segment.c src/index/seg_writer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/index/test_segment tests/index/test_segment.c src/index/seg_writer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_db_index: tests/index/test_db_index.c src/db/db_index.c src/index/ingest_worker.c src/query/query_worker.c src/query/seg_reader.c src/query/query_compile.c src/query/query_node.c src/query/query_parse.c src/query/query_iterator.c src/index/seg_writer.c src/segment/seg_serializer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c src/utils/locked_queue.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/index/test_db_index tests/index/test_db_index.c src/db/db_index.c src/index/ingest_worker.c src/query/query_worker.c src/query/seg_reader.c src/query/query_compile.c src/query/query_node.c src/query/query_parse.c src/query/query_iterator.c src/index/seg_writer.c src/segment/seg_serializer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c src/utils/locked_queue.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc -lpthread

test_lowercase_filter: tests/input/filter/test_lowercase_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/input/filter/test_lowercase_filter tests/input/filter/test_lowercase_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_query_parse: tests/query/test_query_parse.c src/query/query_node.c src/query/query_parse.c src/utils/utils.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/query/test_query_parse tests/query/test_query_parse.c src/query/query_node.c src/query/query_parse.c src/utils/utils.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_query_compile: tests/query/test_query_compile.c src/query/query_compile.c src/query/query_node.c src/query/query_parse.c src/query/query_iterator.c src/index/seg_writer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/query/test_query_compile tests/query/test_query_compile.c src/query/query_compile.c src/query/query_node.c src/query/query_parse.c src/query/query_iterator.c src/index/seg_writer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

test_seg_reader: tests/query/test_seg_reader.c src/query/seg_reader.c src/query/query_compile.c src/query/query_node.c src/query/query_parse.c src/query/query_iterator.c src/index/seg_writer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c src/memory\ alloc/allocator.c src/memory\ alloc/memory_alloc.c include/cjson/cJSON.c include/unity/src/unity.c
	gcc -g -Iinclude -Isrc -DUNITY_OUTPUT_COLOR -DUTF8PROC_STATIC -o tests/query/test_seg_reader tests/query/test_seg_reader.c src/query/seg_reader.c src/query/query_compile.c src/query/query_node.c src/query/query_parse.c src/query/query_iterator.c src/index/seg_writer.c src/segment/segment.c src/index/accumulate/term_accumulator.c src/index/seg_baker.c src/input/tokenize/whitespace_tokenizer.c src/input/tokenize/tokenizer.c src/input/document_parse/document_parse.c src/input/filter/standard_filter.c src/input/filter/lowercase_filter.c src/input/filter/filter.c src/utils/utils.c src/utils/fst.c "src/memory alloc/allocator.c" "src/memory alloc/memory_alloc.c" include/cjson/cJSON.c include/unity/src/unity.c -Linclude/utf8proc -lutf8proc

clean:
	rm -f tests/utils/test_hash_map tests/utils/test_vec tests/utils/test_vec_cc \
	      tests/utils/test_fst tests/utils/test_vec_arena tests/utils/test_vec_cc_sorted \
	      tests/memory_alloc/test_memory_alloc \
	      tests/input/tokenize/test_whitespace_tokenizer \
	      tests/input/document_parse/test_document_parse \
	      tests/input/filter/test_standard_filter tests/input/filter/test_lowercase_filter \
	      tests/index/accumulate/test_term_accumulator \
	      tests/index/test_segment tests/index/test_db_index \
	      tests/query/test_query_parse tests/query/test_query_compile \
	      tests/query/test_seg_reader
