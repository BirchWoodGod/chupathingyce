/*
STEAM_DOWNLOAD_TEST.C

The Steam download's tests on the PC (run_steam_download_test.sh), no Steam:
  units <fixtures>   each piece alone: protobuf, the crypto helpers, zip and
                     gzip, KeyValues, WebSocket frames and the upgrade, CM
                     framing and Multi, the plan (hostile names), chunks
                     (steam_fake_server.py's fixtures: VZa, VSZa, zip; each
                     damaged), a manifest with encrypted names, the file
                     writer and its journal (resume, a damaged .part)
  flow <cm port> <cdn port> <out> <games> [cancel after n progress calls]
                     the whole download against steam_fake_server.py on
                     127.0.0.1; prints one result line; the log goes to
                     <out>/log.txt (the script checks no token is in it)
*/

#include "steam_chunk.h"
#include "steam_cm.h"
#include "steam_crypto.h"
#include "steam_download.h"
#include "steam_file.h"
#include "steam_job.h"
#include "steam_kv.h"
#include "steam_manifest.h"
#include "steam_net.h"
#include "steam_pb.h"
#include "steam_plan.h"
#include "steam_session.h"
#include "steam_ws.h"
#include "steam_zip.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static int failures, checks;

#define CHECK(condition) \
	do \
	{ \
		checks++; \
		if (!(condition)) \
		{ \
			failures++; \
			fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		} \
	} while (0)

static uint8_t *read_file(const char *path, size_t *size)
{
	FILE *file = fopen(path, "rb");
	uint8_t *data;
	long length;

	if (!file)
		return NULL;
	fseek(file, 0, SEEK_END);
	length = ftell(file);
	fseek(file, 0, SEEK_SET);
	data = malloc((size_t)length + 1);
	if (data && fread(data, 1, (size_t)length, file) != (size_t)length)
	{
		free(data);
		data = NULL;
	}
	fclose(file);
	*size = (size_t)length;
	return data;
}

/* ---------- protobuf */

static void test_pb(void)
{
	uint8_t buffer[256];
	struct steam_pb_writer writer;
	struct steam_pb_reader reader;
	struct steam_pb_field field;
	size_t nested;

	steam_pb_writer_init(&writer, buffer, sizeof(buffer));
	steam_pb_put_varint(&writer, 1, 300);
	steam_pb_put_int32(&writer, 2, -5);
	steam_pb_put_fixed64(&writer, 3, 0x0110000100000000ull);
	nested = steam_pb_begin(&writer, 4);
	steam_pb_put_string(&writer, 1, "inner");
	steam_pb_end(&writer, nested);
	steam_pb_put_fixed32(&writer, 536870911, 7);
	CHECK(!writer.error);
	steam_pb_reader_init(&reader, buffer, writer.size);
	CHECK(steam_pb_next(&reader, &field) == 1 && field.number == 1 && field.value == 300);
	CHECK(steam_pb_next(&reader, &field) == 1 && field.number == 2 && steam_pb_int32(&field) == -5);
	CHECK(steam_pb_next(&reader, &field) == 1 && field.number == 3 && field.value == 0x0110000100000000ull);
	CHECK(steam_pb_next(&reader, &field) == 1 && field.number == 4 && field.size == 7);
	{
		struct steam_pb_reader inner;
		struct steam_pb_field item;

		steam_pb_reader_init(&inner, field.data, field.size);
		CHECK(steam_pb_next(&inner, &item) == 1 && item.size == 5 && !memcmp(item.data, "inner", 5));
		CHECK(steam_pb_next(&inner, &item) == 0);
	}
	CHECK(steam_pb_next(&reader, &field) == 1 && field.number == 536870911 && field.value == 7);
	CHECK(steam_pb_next(&reader, &field) == 0);
	/* refused: past the end, an 11-byte varint, field 0, a group */
	{
		static const uint8_t past[] = { 0x0a, 0x05, 'a' };
		static const uint8_t long_varint[] = { 0x08, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01 };
		static const uint8_t tenth[] = { 0x08, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02 };
		static const uint8_t zero[] = { 0x00, 0x01 };
		static const uint8_t group[] = { 0x0b, 0x0c };

		steam_pb_reader_init(&reader, past, sizeof(past));
		CHECK(steam_pb_next(&reader, &field) == -1 && steam_pb_next(&reader, &field) == -1);
		steam_pb_reader_init(&reader, long_varint, sizeof(long_varint));
		CHECK(steam_pb_next(&reader, &field) == -1);
		steam_pb_reader_init(&reader, tenth, sizeof(tenth));
		CHECK(steam_pb_next(&reader, &field) == -1);
		steam_pb_reader_init(&reader, zero, sizeof(zero));
		CHECK(steam_pb_next(&reader, &field) == -1);
		steam_pb_reader_init(&reader, group, sizeof(group));
		CHECK(steam_pb_next(&reader, &field) == -1);
	}
	/* a writer that does not fit writes nothing past its buffer */
	steam_pb_writer_init(&writer, buffer, 4);
	steam_pb_put_string(&writer, 1, "too long for four bytes");
	CHECK(writer.error && writer.size <= 4);
}

/* ---------- crypto, zip */

static void test_crypto(void)
{
	uint8_t digest[20], out[64];
	char hex[41];

	steam_sha1("abc", 3, digest);
	steam_hex(digest, 20, hex);
	CHECK(!strcmp(hex, "a9993e364706816aba3e25717850c26c9cd0d89d"));
	CHECK(steam_crc32(0, "123456789", 9) == 0xcbf43926u);
	/* (Adler-32 from 0: zlib's adler32(0, "abc") ) */
	CHECK(steam_adler32_zero("abc", 3) == ((uint32_t)(97 + 195 + 294) << 16 | 294));
	CHECK(steam_base64_decode("aGVsbG8=", 8, out, sizeof(out)) == 5 && !memcmp(out, "hello", 5));
	CHECK(steam_base64_decode("a@==", 4, out, sizeof(out)) < 0);
	{
		uint8_t key[32] = { 0 }, data[48] = { 0 };

		/* (whole blocks of zeros under a zero key: the padding is wrong) */
		CHECK(steam_symmetric_decrypt(key, data, sizeof(data), out) < 0);
		CHECK(steam_symmetric_decrypt(key, data, 31, out) < 0);
	}
}

static void test_zip(const char *fixtures)
{
	char path[600];
	size_t size, entry;
	uint8_t *zip, *out;
	char error[128];

	snprintf(path, sizeof(path), "%s/manifest.zip", fixtures);
	zip = read_file(path, &size);
	CHECK(zip != NULL);
	if (!zip)
		return;
	CHECK(steam_zip_entry_size(zip, size, 64u << 20, &entry));
	out = malloc(entry + 1);
	CHECK(steam_zip_extract(zip, size, out, entry, error, sizeof(error)));
	/* a byte of the data changed: the CRC refuses it (or it does not inflate) */
	zip[40] ^= 0x10;
	CHECK(!steam_zip_extract(zip, size, out, entry, error, sizeof(error)));
	zip[40] ^= 0x10;
	/* cut short */
	CHECK(!steam_zip_entry_size(zip, size - 1, 64u << 20, &entry) || !steam_zip_extract(zip, size - 1, out, entry, error,
		sizeof(error)));
	free(out);
	free(zip);
}

/* ---------- KeyValues */

static void test_kv(void)
{
	static const char text[] =
		"\"appinfo\"\n{\n\t\"appid\" \"976730\"\n\t\"depots\"\n\t{\n\t\t\"976733\"\n\t\t{\n\t\t\t\"manifests\"\n\t\t\t{\n"
		"\t\t\t\t\"public\"\n\t\t\t\t{\n\t\t\t\t\t\"gid\"\t\"886692270880710564\"\n\t\t\t\t}\n\t\t\t}\n\t\t}\n"
		"\t\t\"976734\" { \"manifests\" { \"public\" \"7232036684651310417\" } } // old form\n"
		"\t\t\"escaped\\\"key\" \"a\\\\b\" [$WIN32]\n\t}\n}\n";
	struct steam_kv kv;
	char error[128];
	uint64_t gid = 0;

	CHECK(steam_kv_parse(text, sizeof(text), &kv, error, sizeof(error)));
	CHECK(steam_kv_depot_manifest(&kv, 976733, "public", &gid) && gid == 886692270880710564ull);
	CHECK(steam_kv_depot_manifest(&kv, 976734, "PUBLIC", &gid) && gid == 7232036684651310417ull);
	CHECK(!steam_kv_depot_manifest(&kv, 976735, "public", &gid));
	{
		const struct steam_kv_node *node = steam_kv_path(&kv, "appinfo/depots/escaped\"key");

		CHECK(node && node->value && !strcmp(node->value, "a\\b"));
	}
	steam_kv_free(&kv);
	CHECK(!steam_kv_parse("\"a\" { \"b\" \"c\"", 14, &kv, error, sizeof(error)));
	CHECK(!steam_kv_parse("}", 1, &kv, error, sizeof(error)));
	CHECK(!steam_kv_parse("\"a\"", 3, &kv, error, sizeof(error)));
	{
		/* 40 levels: refused */
		char deep[400];
		int level;

		deep[0] = 0;
		for (level = 0; level < 40; level++)
			strcat(deep, "a{");
		for (level = 0; level < 40; level++)
			strcat(deep, "}");
		CHECK(!steam_kv_parse(deep, strlen(deep), &kv, error, sizeof(error)));
	}
	/* a gid past 64 bits: not a gid */
	{
		static const char big[] = "\"appinfo\" { \"depots\" { \"1\" { \"manifests\" { \"public\" \"18446744073709551616\" } } } }";

		CHECK(steam_kv_parse(big, sizeof(big) - 1, &kv, error, sizeof(error)));
		CHECK(!steam_kv_depot_manifest(&kv, 1, "public", &gid));
		steam_kv_free(&kv);
	}
}

/* ---------- WebSocket */

static void test_ws(void)
{
	struct steam_ws_frame frame;
	static const uint8_t binary[] = { 0x82, 0x03, 1, 2, 3 };
	static const uint8_t masked[] = { 0x82, 0x83, 0, 0, 0, 0, 1, 2, 3 };
	static const uint8_t long_ping[] = { 0x89, 0x7e, 0x00, 0x80 };
	static const uint8_t short_form[] = { 0x82, 0x7e, 0x00, 0x10 };
	static const uint8_t huge[] = { 0x82, 0x7f, 0, 0, 0, 0, 0x10, 0, 0, 0 };
	static const uint8_t rsv[] = { 0xc2, 0x00 };
	static const uint8_t opcode[] = { 0x83, 0x00 };
	char response[512];

	CHECK(steam_ws_frame_parse(binary, sizeof(binary), &frame) == 2 && frame.payload_size == 3);
	CHECK(steam_ws_frame_parse(binary, 1, &frame) == 0);
	CHECK(steam_ws_frame_parse(masked, sizeof(masked), &frame) == -1);
	CHECK(steam_ws_frame_parse(long_ping, sizeof(long_ping), &frame) == -1);
	CHECK(steam_ws_frame_parse(short_form, sizeof(short_form), &frame) == -1);
	CHECK(steam_ws_frame_parse(huge, sizeof(huge), &frame) == -1);
	CHECK(steam_ws_frame_parse(rsv, sizeof(rsv), &frame) == -1);
	CHECK(steam_ws_frame_parse(opcode, sizeof(opcode), &frame) == -1);
	/* RFC 6455's example key */
	snprintf(response, sizeof(response), "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
		"Connection: Upgrade\r\nSec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n");
	CHECK(steam_ws_response_ok(response, strlen(response), "dGhlIHNhbXBsZSBub25jZQ=="));
	CHECK(!steam_ws_response_ok(response, strlen(response), "AAAAAAAAAAAAAAAAAAAAAA=="));
	CHECK(!steam_ws_response_ok("HTTP/1.1 200 OK\r\n\r\n", 19, "dGhlIHNhbXBsZSBub25jZQ=="));
	{
		/* a fragmented message, a ping between, then a close */
		static const uint8_t stream[] = { 0x02, 0x02, 'a', 'b', 0x89, 0x00, 0x80, 0x01, 'c', 0x82, 0x00, 0x88, 0x00 };
		static const uint8_t stray[] = { 0x80, 0x01, 'x' };

		CHECK(steam_ws_feed_test(stream, sizeof(stream)) == 2);
		CHECK(steam_ws_feed_test(stray, sizeof(stray)) == -1);
	}
}

/* ---------- CM */

static int multi_seen;

static int count_multi(void *context, const struct steam_cm_message *message)
{
	(void)context;
	if (message->emsg == 751 && message->header.job_target == 9)
		multi_seen++;
	return 0;
}

static void test_cm(void)
{
	uint8_t buffer[512], body[300];
	struct steam_cm_header header;
	struct steam_cm_message message;
	struct steam_pb_writer writer;
	long length;

	memset(&header, 0, sizeof(header));
	header.steamid = 76561198000000000ull;
	header.session_id = 42;
	header.job_source = 7;
	header.job_target = STEAM_JOB_NONE;
	snprintf(header.job_name, sizeof(header.job_name), "Authentication.RevokeToken#1");
	length = steam_cm_build(buffer, sizeof(buffer), STEAM_EMSG_SERVICE_METHOD_CALL, &header, "xy", 2);
	CHECK(length > 0);
	CHECK(steam_cm_parse(buffer, (size_t)length, &message) && message.emsg == STEAM_EMSG_SERVICE_METHOD_CALL &&
		message.header.steamid == header.steamid && message.header.session_id == 42 && message.header.job_source == 7 &&
		message.header.job_target == STEAM_JOB_NONE && !strcmp(message.header.job_name, header.job_name) &&
		message.body_size == 2 && !memcmp(message.body, "xy", 2));
	CHECK(!steam_cm_parse(buffer, 7, &message));
	buffer[3] &= 0x7f;
	CHECK(!steam_cm_parse(buffer, (size_t)length, &message));
	/* a Multi (not zipped) of two messages, one with job target 9 */
	{
		uint8_t inner[64], payload[160];
		long a, b;
		size_t used = 0;

		header.job_source = STEAM_JOB_NONE;
		header.job_target = 9;
		header.job_name[0] = 0;
		a = steam_cm_build(inner, sizeof(inner), 751, &header, "", 0);
		payload[0] = (uint8_t)a, payload[1] = payload[2] = payload[3] = 0;
		memcpy(payload + 4, inner, (size_t)a);
		used = 4 + (size_t)a;
		header.job_target = STEAM_JOB_NONE;
		b = steam_cm_build(inner, sizeof(inner), 768, &header, "", 0);
		payload[used] = (uint8_t)b, payload[used + 1] = payload[used + 2] = payload[used + 3] = 0;
		memcpy(payload + used + 4, inner, (size_t)b);
		used += 4 + (size_t)b;
		steam_pb_writer_init(&writer, body, sizeof(body));
		steam_pb_put_bytes(&writer, 2, payload, used);
		CHECK(steam_cm_multi(body, writer.size, count_multi, NULL) == 2 && multi_seen == 1);
		/* a length past the end */
		payload[0] = 200;
		steam_pb_writer_init(&writer, body, sizeof(body));
		steam_pb_put_bytes(&writer, 2, payload, used);
		CHECK(steam_cm_multi(body, writer.size, NULL, NULL) == -1);
		/* a size_unzipped with no gzip */
		steam_pb_writer_init(&writer, body, sizeof(body));
		steam_pb_put_varint(&writer, 1, 100);
		steam_pb_put_bytes(&writer, 2, payload, used);
		CHECK(steam_cm_multi(body, writer.size, NULL, NULL) == -1);
		steam_pb_writer_init(&writer, body, sizeof(body));
		steam_pb_put_varint(&writer, 1, 1u << 30);
		steam_pb_put_bytes(&writer, 2, payload, used);
		CHECK(steam_cm_multi(body, writer.size, NULL, NULL) == -1);
	}
	/* the CDN list: a mandatory-HTTPS cache taken, plain and proxies not */
	{
		uint8_t list[400], server[200];
		struct steam_pb_writer item;
		struct steam_cdn_server servers[4];

		steam_pb_writer_init(&writer, list, sizeof(list));
		steam_pb_writer_init(&item, server, sizeof(server));
		steam_pb_put_string(&item, 1, "SteamCache");
		steam_pb_put_string(&item, 8, "cache1-iad1.steamcontent.com");
		steam_pb_put_string(&item, 12, "mandatory");
		steam_pb_put_bytes(&writer, 1, server, item.size);
		steam_pb_writer_init(&item, server, sizeof(server));
		steam_pb_put_string(&item, 1, "CDN");
		steam_pb_put_string(&item, 8, "plain.example");
		steam_pb_put_string(&item, 12, "unavailable");
		steam_pb_put_bytes(&writer, 1, server, item.size);
		steam_pb_writer_init(&item, server, sizeof(server));
		steam_pb_put_string(&item, 1, "SteamCache");
		steam_pb_put_string(&item, 8, "evil host/../x");
		steam_pb_put_string(&item, 12, "mandatory");
		steam_pb_put_bytes(&writer, 1, server, item.size);
		CHECK(steam_parse_cdn_servers(list, writer.size, 976730, servers, 4) == 1 &&
			!strcmp(servers[0].host, "cache1-iad1.steamcontent.com"));
	}
	{
		static const char json[] = "{\"response\":{\"serverlist\":[{\"endpoint\":\"cmp1-ord1.steamserver.net:443\","
			"\"type\":\"websockets\"},{\"endpoint\":\"bad host:443\"},{\"endpoint\":\"x.net:99999\"},"
			"{\"endpoint\":\"cmp2-sea1.steamserver.net:27021\"}]}}";
		char urls[4][STEAM_HOST_MAXIMUM + 32];

		CHECK(steam_parse_cm_list(json, sizeof(json) - 1, urls, 4) == 2 &&
			!strcmp(urls[0], "wss://cmp1-ord1.steamserver.net:443/cmsocket/"));
	}
}

/* ---------- the plan */

static void test_plan(void)
{
	char names[8][64], depot_path[100], destination[100], path[300];
	const struct steam_plan_file *file;
	size_t count;
	static const char table[] = "conduit-13\r\n  handel_gothic-11 \n../evil\nCON\nconduit-13\n\na/b\n";

	file = steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO1_CAMPAIGN, "halo1/maps/A10.map");
	CHECK(file && !strcmp(file->destination, "mcc/halo1/maps/a10.map") && file->root == STEAM_ROOT_CE);
	CHECK(steam_plan_path(file, "ux0:data/project-ark", "ux0:data/project-ark-insider", path, sizeof(path)) &&
		!strcmp(path, "ux0:data/project-ark/mcc/halo1/maps/a10.map"));
	CHECK(!steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO1_MULTIPLAYER, "halo1/maps/a10.map"));
	/* bitmaps.map from 976733 when Halo CE is chosen, never twice */
	CHECK(steam_plan_match(STEAM_GAME_HALO_CE, STEAM_DEPOT_HALO1_CAMPAIGN, "halo1/maps/bitmaps.map"));
	CHECK(!steam_plan_match(STEAM_GAME_HALO_CE, STEAM_DEPOT_HALO1_MULTIPLAYER, "halo1/maps/bitmaps.map"));
	/* shared.map from 976736 with multiplayer, else from 976735 */
	CHECK(steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO2_MULTIPLAYER, "halo2/h2_maps_win64_dx11/shared.map"));
	CHECK(!steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO2_CAMPAIGN, "halo2/h2_maps_win64_dx11/shared.map"));
	CHECK(steam_plan_match(STEAM_GAME_HALO2_CAMPAIGN, STEAM_DEPOT_HALO2_CAMPAIGN, "halo2/h2_maps_win64_dx11/shared.map"));
	file = steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO2_MULTIPLAYER, "halo2/h2_maps_win64_dx11/beavercreek.map");
	CHECK(file && !strcmp(file->destination, "halo2/maps/h2_beavercreek.map"));
	/* hostile names never match */
	CHECK(!steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO1_CAMPAIGN, "halo1/maps/../maps/a10.map"));
	CHECK(!steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO1_CAMPAIGN, "/halo1/maps/a10.map"));
	CHECK(!steam_plan_name_plain("halo1//maps"));
	CHECK(!steam_plan_name_plain("c:evil"));
	CHECK(!steam_plan_name_plain("a/./b"));
	CHECK(steam_plan_name_plain("halo1/maps/a10.map"));
	count = steam_plan_font_names(table, sizeof(table) - 1, names, 8);
	CHECK(count == 2 && !strcmp(names[0], "conduit-13") && !strcmp(names[1], "handel_gothic-11"));
	CHECK(steam_plan_font_paths("conduit-13", depot_path, sizeof(depot_path), destination, sizeof(destination)) &&
		!strcmp(destination, "halo2/h2_fonts/conduit-13"));
	CHECK(!steam_plan_font_paths("..", depot_path, sizeof(depot_path), destination, sizeof(destination)));
	{
		uint8_t head[16] = { 'd', 'a', 'e', 'h', 13, 0, 0, 0 };

		CHECK(steam_plan_header_ok(STEAM_KIND_MCC_MAP, "x.map", head, 16, 1000));
		head[4] = 7;
		CHECK(!steam_plan_header_ok(STEAM_KIND_MCC_MAP, "x.map", head, 16, 1000));
		CHECK(!steam_plan_header_ok(STEAM_KIND_H2_MAP, "x.map", head, 16, 300u << 20));
	}
}

/* ---------- chunks */

static void test_chunks(const char *fixtures)
{
	char path[600], line[512];
	FILE *list;
	struct steam_chunk_work work;
	int seen = 0;

	snprintf(path, sizeof(path), "%s/fixtures.txt", fixtures);
	list = fopen(path, "r");
	CHECK(list != NULL);
	if (!list)
		return;
	steam_chunk_work_init(&work);
	while (fgets(line, sizeof(line), list))
	{
		char name[64], sha[41], key_hex[65], error[128];
		unsigned int checksum, size, compressed;
		struct steam_chunk_info info;
		uint8_t key[32], *data, *output;
		size_t data_size;

		if (sscanf(line, "%63s %40s %x %u %u %64s", name, sha, &checksum, &size, &compressed, key_hex) != 6)
			continue;
		memset(&info, 0, sizeof(info));
		steam_unhex(sha, 40, info.sha, 20);
		steam_unhex(key_hex, 64, key, 32);
		info.checksum = checksum;
		info.size = size;
		info.compressed_size = compressed;
		snprintf(path, sizeof(path), "%s/%s.bin", fixtures, name);
		data = read_file(path, &data_size);
		output = malloc(size);
		CHECK(data && output);
		if (!data || !output)
			continue;
		CHECK(steam_chunk_process(&work, key, &info, data, data_size, output, error, sizeof(error)));
		if (error[0])
			fprintf(stderr, "  %s: %s\n", name, error);
		/* each byte region damaged: refused, never handed back as good */
		{
			size_t at;

			for (at = 0; at < data_size; at += data_size / 7 + 1)
			{
				data[at] ^= 0x41;
				CHECK(!steam_chunk_process(&work, key, &info, data, data_size, output, error, sizeof(error)));
				data[at] ^= 0x41;
			}
		}
		/* the wrong key, the wrong size, the wrong SHA-1 */
		key[0] ^= 1;
		CHECK(!steam_chunk_process(&work, key, &info, data, data_size, output, error, sizeof(error)));
		key[0] ^= 1;
		info.size--;
		CHECK(!steam_chunk_process(&work, key, &info, data, data_size, output, error, sizeof(error)));
		info.size++;
		info.sha[3] ^= 1;
		CHECK(!steam_chunk_process(&work, key, &info, data, data_size, output, error, sizeof(error)));
		CHECK(!steam_chunk_process(&work, key, &info, data, data_size - 16, output, error, sizeof(error)));
		free(data);
		free(output);
		seen++;
	}
	fclose(list);
	steam_chunk_work_free(&work);
	CHECK(seen == 6);
}

/* ---------- a manifest with encrypted names */

static int hostile_written, files_seen, names_ok;

static int manifest_visit(void *context, const struct steam_manifest_file *file)
{
	(void)context;
	files_seen++;
	names_ok += file->name_hash_checked && file->name_hash_ok;
	if (steam_plan_match(STEAM_GAMES_ALL, STEAM_DEPOT_HALO2_MULTIPLAYER, file->name) && strstr(file->name, ".."))
		hostile_written++;
	return 0;
}

static void test_manifest(const char *fixtures)
{
	char path[600], key_hex[80], error[160];
	uint8_t key[32], *zip, *manifest;
	size_t size = 0, entry = 0;
	struct steam_manifest_metadata metadata;
	unsigned int expected_files = 0;
	unsigned long long gid = 0;
	FILE *file;

	snprintf(path, sizeof(path), "%s/manifest.key", fixtures);
	file = fopen(path, "r");
	CHECK(file && fscanf(file, "%64s %u %llu", key_hex, &expected_files, &gid) == 3);
	if (file)
		fclose(file);
	steam_unhex(key_hex, 64, key, 32);
	snprintf(path, sizeof(path), "%s/manifest.zip", fixtures);
	zip = read_file(path, &size);
	CHECK(zip && steam_zip_entry_size(zip, size, 64u << 20, &entry));
	manifest = malloc(entry + 1);
	CHECK(steam_zip_extract(zip, size, manifest, entry, error, sizeof(error)));
	CHECK(steam_manifest_parse(manifest, entry, key, &metadata, manifest_visit, NULL, error, sizeof(error)) == 0);
	CHECK(metadata.filenames_encrypted && metadata.gid == gid && files_seen == (int)expected_files &&
		names_ok == files_seen && hostile_written == 0);
	CHECK(steam_manifest_crc_ok(manifest, entry, &metadata));
	/* no key: refused; the wrong key: refused */
	CHECK(steam_manifest_parse(manifest, entry, NULL, &metadata, NULL, NULL, error, sizeof(error)) != 0);
	key[5] ^= 1;
	CHECK(steam_manifest_parse(manifest, entry, key, &metadata, NULL, NULL, error, sizeof(error)) != 0);
	/* every truncation: refused or parsed, never a crash */
	{
		size_t cut;

		for (cut = 0; cut < entry; cut += entry / 97 + 1)
			steam_manifest_parse(manifest, cut, NULL, &metadata, NULL, NULL, error, sizeof(error));
	}
	free(zip);
	free(manifest);
}

/* ---------- the file writer and journal */

/* ---------- connections: plain only to a loopback address */

static void test_net(void)
{
	struct steam_stream stream;
	char host[300], path[300], error[200];

	CHECK(!steam_net_open(&stream, "ws://10.1.2.3/cmsocket/", host, sizeof(host), path, sizeof(path), error,
		sizeof(error)) && strstr(error, "loopback"));
	CHECK(!steam_net_open(&stream, "http://cm.example.com/x", host, sizeof(host), path, sizeof(path), error,
		sizeof(error)) && strstr(error, "loopback"));
	CHECK(!steam_net_open(&stream, "ftp://127.0.0.1/x", host, sizeof(host), path, sizeof(path), error, sizeof(error)));
	CHECK(!steam_net_open(&stream, "wss://bad host/x", host, sizeof(host), path, sizeof(path), error, sizeof(error)));
}

static void test_file(const char *folder)
{
	uint8_t data[3 * 1000];
	struct steam_chunk_info chunks[3];
	struct steam_manifest_file file;
	struct steam_file_job job;
	char path[600], error[200];
	unsigned int index;

	memset(&file, 0, sizeof(file));
	memcpy(data, "daeh\x0d\0\0\0", 8);
	for (index = 8; index < sizeof(data); index++)
		data[index] = (uint8_t)(index * 7);
	for (index = 0; index < 3; index++)
	{
		memset(&chunks[index], 0, sizeof(chunks[index]));
		chunks[index].offset = index * 1000;
		chunks[index].size = 1000;
		steam_sha1(data + index * 1000, 1000, chunks[index].sha);
	}
	snprintf(file.name, sizeof(file.name), "halo1/maps/a10.map");
	file.size = sizeof(data);
	file.chunk_count = 3;
	file.chunks = chunks;
	file.covered = 1;
	file.has_sha_content = 1;
	steam_sha1(data, sizeof(data), file.sha_content);
	snprintf(path, sizeof(path), "%s/file-test.map", folder);
	remove(path);
	CHECK(steam_file_open(&job, path, 1, 2, &file, STEAM_KIND_MCC_MAP, "x.map", error, sizeof(error)) == STEAM_FILE_STARTED);
	/* the last chunk first, then stop */
	CHECK(steam_file_write(&job, 2, data + 2000, error, sizeof(error)));
	CHECK(steam_file_write(&job, 0, data, error, sizeof(error)));
	steam_file_close(&job);
	/* damage chunk 0 in the .part: the resume takes chunk 2 alone */
	{
		char part[620];
		FILE *damaged;

		snprintf(part, sizeof(part), "%s.part", path);
		damaged = fopen(part, "r+b");
		CHECK(damaged != NULL);
		if (damaged)
		{
			fseek(damaged, 10, SEEK_SET);
			fputc('X', damaged);
			fclose(damaged);
		}
	}
	CHECK(steam_file_open(&job, path, 1, 2, &file, STEAM_KIND_MCC_MAP, "x.map", error, sizeof(error)) == STEAM_FILE_STARTED);
	CHECK(job.done_count == 1 && job.done[2] && !job.done[0]);
	CHECK(!steam_file_finish(&job, error, sizeof(error)) || 0);
	steam_file_close(&job);
	CHECK(steam_file_open(&job, path, 1, 2, &file, STEAM_KIND_MCC_MAP, "x.map", error, sizeof(error)) == STEAM_FILE_STARTED);
	CHECK(steam_file_write(&job, 0, data, error, sizeof(error)));
	CHECK(steam_file_write(&job, 1, data + 1000, error, sizeof(error)));
	CHECK(steam_file_finish(&job, error, sizeof(error)));
	{
		size_t size;
		uint8_t *written = read_file(path, &size);

		CHECK(written && size == sizeof(data) && !memcmp(written, data, size));
		free(written);
	}
	/* there and whole: already */
	CHECK(steam_file_open(&job, path, 1, 2, &file, STEAM_KIND_MCC_MAP, "x.map", error, sizeof(error)) == STEAM_FILE_ALREADY);
	/* a journal for another gid: ignored (nothing taken from it) */
	{
		uint8_t marks[3] = { 0 };
		static const char other[] = "steamdl-journal 1\ndepot 1\ngid 3\nsize 3000\nchunks 3\n0 0000\n";

		CHECK(steam_file_journal_parse(other, sizeof(other) - 1, 1, 2, 3000, 3, chunks, marks) == -1);
	}
	remove(path);
}

/* ---------- the flow against the fake server */

static FILE *log_file;
static int cancel_after = -1, progress_calls;

static void log_line(void *context, const char *line)
{
	(void)context;
	fprintf(log_file, "%s\n", line);
	fflush(log_file);
}

static int show_qr(void *context, const char *url)
{
	(void)context;
	fprintf(log_file, "QR: %s\n", url);
	return 0;
}

static int progress(void *context, uint64_t done, uint64_t total, const char *file)
{
	(void)context;
	(void)done;
	(void)total;
	(void)file;
	return cancel_after >= 0 && ++progress_calls > cancel_after;
}

static int64_t free_space(void *context, const char *root)
{
	(void)context;
	(void)root;
	return 64ll << 30;
}

static int flow(int argc, char **argv)
{
	struct steam_download_options options;
	struct steam_download_callbacks callbacks;
	struct steam_download_result result;
	char cm[128], cdn[128], log_path[600], marker[600], ce_root[600], app_root[600];
	const char *cdn_list[1];

	if (argc < 6)
		return 2;
	/* (STEAM_TEST_TLS=1: wss and https to localhost, the test's own authority built in) */
	if (getenv("STEAM_TEST_TLS"))
	{
		snprintf(cm, sizeof(cm), "wss://localhost:%s/cmsocket/", argv[2]);
		snprintf(cdn, sizeof(cdn), "https://localhost:%s", argv[3]);
	}
	else
	{
		snprintf(cm, sizeof(cm), "ws://127.0.0.1:%s/cmsocket/", argv[2]);
		snprintf(cdn, sizeof(cdn), "http://127.0.0.1:%s", argv[3]);
	}
	snprintf(log_path, sizeof(log_path), "%s/log.txt", argv[4]);
	snprintf(marker, sizeof(marker), "%s/steam-session.txt", argv[4]);
	snprintf(ce_root, sizeof(ce_root), "%s/card/project-ark", argv[4]);
	snprintf(app_root, sizeof(app_root), "%s/card/project-ark-insider", argv[4]);
	if (argc > 6)
		cancel_after = atoi(argv[6]);
	log_file = fopen(log_path, "a");
	if (!log_file)
		return 2;
	cdn_list[0] = cdn;
	memset(&options, 0, sizeof(options));
	options.games = (uint32_t)strtoul(argv[5], NULL, 0);
	options.cm_url = cm;
	options.cdn_override = cdn_list;
	options.cdn_override_count = 1;
	options.ce_root = ce_root;
	options.app_root = app_root;
	options.marker_path = marker;
	memset(&callbacks, 0, sizeof(callbacks));
	callbacks.show_qr = show_qr;
	callbacks.progress = progress;
	callbacks.log = log_line;
	callbacks.free_space = free_space;
	steam_download_run(&options, &callbacks, &result);
	printf("result ok=%d cancelled=%d files=%u already=%u downloaded=%llu written=%llu retried=%u revoked=%d "
		"logged_off=%d error=%s\n", result.ok, result.cancelled, result.files_done, result.files_already,
		(unsigned long long)result.bytes_downloaded, (unsigned long long)result.bytes_written, result.chunks_retried,
		result.revoked, result.logged_off, result.error[0] ? result.error : "-");
	fclose(log_file);
	return 0;
}

/* ---------- the job (steam_job.c) against the fake server */

static void job_log(const char *line)
{
	fprintf(log_file, "%s\n", line);
	fflush(log_file);
}

static int job(int argc, char **argv)
{
	struct steam_job_options options;
	struct steam_job_platform hooks;
	struct steam_job_status status;
	char log_path[600];
	unsigned int qr_serial = 0;
	int qr_size = 0, phases = 0, last_phase = -1, polls = 0, cancel_at = argc > 6 ? atoi(argv[6]) : -1;

	if (argc < 6)
		return 2;
	snprintf(log_path, sizeof(log_path), "%s/log.txt", argv[4]);
	log_file = fopen(log_path, "a");
	if (!log_file)
		return 2;
	memset(&hooks, 0, sizeof(hooks));
	hooks.log = job_log;
	steam_job_set_platform(&hooks);
	memset(&options, 0, sizeof(options));
	options.games = atoi(argv[5]);
	if (getenv("STEAM_TEST_TLS"))
	{
		snprintf(options.cm_url, sizeof(options.cm_url), "wss://localhost:%s/cmsocket/", argv[2]);
		snprintf(options.cdn_override, sizeof(options.cdn_override), "https://localhost:%s", argv[3]);
	}
	else
	{
		snprintf(options.cm_url, sizeof(options.cm_url), "ws://127.0.0.1:%s/cmsocket/", argv[2]);
		snprintf(options.cdn_override, sizeof(options.cdn_override), "http://127.0.0.1:%s", argv[3]);
	}
	snprintf(options.ce_root, sizeof(options.ce_root), "%s/card/project-ark", argv[4]);
	snprintf(options.app_root, sizeof(options.app_root), "%s/card/project-ark-insider", argv[4]);
	snprintf(options.marker_path, sizeof(options.marker_path), "%s/steam-session.txt", argv[4]);
	if (!steam_job_start(&options) || steam_job_start(&options))
	{
		printf("result job did not start (or started twice)\n");
		return 1;
	}
	for (;;)
	{
		struct timespec step = { 0, 20 * 1000 * 1000 };

		steam_job_get(&status);
		if (status.phase != last_phase)
		{
			phases++;
			last_phase = status.phase;
			fprintf(log_file, "phase %d\n", status.phase);
		}
		if (status.qr_size)
			qr_size = status.qr_size;
		if (status.qr_serial > qr_serial)
			qr_serial = status.qr_serial;
		if (status.phase == STEAM_JOB_DOWNLOADING && cancel_at >= 0 && ++polls > cancel_at)
		{
			steam_job_cancel();
			cancel_at = -1;
		}
		if (status.phase == STEAM_JOB_DONE || status.phase == STEAM_JOB_FAILED || status.phase == STEAM_JOB_CANCELLED)
			break;
		nanosleep(&step, NULL);
	}
	printf("result ok=%d cancelled=%d files=%u already=%u qr=%d serials=%u attempts=%d revoked=%d logged_off=%d "
		"session_lost=%d waits=%u phases=%d error=%s\n", status.phase == STEAM_JOB_DONE,
		status.phase == STEAM_JOB_CANCELLED, status.files_done, status.files_already, qr_size, qr_serial, status.attempts,
		status.revoked, status.logged_off, status.session_lost, status.network_waits, phases,
		status.error[0] ? status.error : "-");
	CHECK(steam_job_forget());
	fclose(log_file);
	return 0;
}

static void test_qr(void)
{
	uint8_t modules[57 * 57];
	int size = steam_job_qr_encode("https://s.team/q/1/1234567890123456789", modules, 57);

	/* (version 3, medium: 29 modules; the finder's corner dark, its ring light) */
	CHECK(size == 29 && modules[0] == 1 && modules[1 * 29 + 1] == 0 && modules[3 * 29 + 3] == 1);
	CHECK(steam_job_qr_encode("https://s.team/q/1/x", modules, 20) == 0);
}

int main(int argc, char **argv)
{
	if (argc >= 2 && !strcmp(argv[1], "job"))
		return job(argc, argv);
	if (argc >= 3 && !strcmp(argv[1], "units"))
	{
		test_pb();
		test_crypto();
		test_zip(argv[2]);
		test_kv();
		test_ws();
		test_cm();
		test_plan();
		test_chunks(argv[2]);
		test_manifest(argv[2]);
		test_file(argv[2]);
		test_net();
		test_qr();
		printf("-- %d of %d checks failed\n", failures, checks);
		return failures != 0;
	}
	if (argc >= 2 && !strcmp(argv[1], "flow"))
		return flow(argc, argv);
	fprintf(stderr, "usage: steam_download_test units <fixtures> | flow <cm port> <cdn port> <out> <games> [cancel]\n");
	return 2;
}
