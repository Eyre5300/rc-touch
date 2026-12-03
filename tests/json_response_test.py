"""Check the actual bounded response writer against full ArduinoJson output."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parents[1]
source = (root / 'include/automation_service.h').read_text()
writer = source[source.index('class JsonResponseWriter {'):source.index('void writeConfiguration(')]
build = root / '.test-build'
build.mkdir(exist_ok=True)
test = r'''
#include <ArduinoJson.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include <cassert>
#include <iostream>
using String=std::string;
struct Transport {std::string wire;std::vector<size_t> sizes;bool shortWrite=false,stopped=false;};
struct Client {Transport* t;size_t write(const uint8_t* p,size_t n){t->sizes.push_back(n);if(t->shortWrite)return n-1;t->wire.append(reinterpret_cast<const char*>(p),n);return n;}void stop(){t->stopped=true;}bool flush(int){return true;}};
struct Server {Transport t;Client client(){return {&t};}} server;
struct Manager {Server* server;} wm{&server};
WRITER
int main(){
 DynamicJsonDocument d(20000);auto list=d.to<JsonArray>();
 for(int i=0;i<60;i++){auto o=list.createNestedObject();o["id"]=i;o["name"]="动作\\\"\nUSB15";o["cmd"]="NOW_0S2710,1S1388,2S3e8_1";}
 std::string expected;serializeJson(d,expected);expected="{\"entries\":"+expected+"}";
 JsonResponseWriter count(false);count.text("{\"entries\":");count.document(d);count.text("}");assert(count.length==expected.size());assert(server.t.wire.empty());
 JsonResponseWriter body(true);assert(body.ready());body.text("{\"entries\":");body.document(d);body.text("}");body.finish();assert(body.length==count.length);assert(server.t.wire==expected);assert(server.t.sizes.size()>3);for(auto n:server.t.sizes)assert(n<=768);assert(!server.t.stopped);
 server.t=Transport{};server.t.shortWrite=true;JsonResponseWriter broken(true);broken.text(std::string(2000,'x'));broken.finish();assert(server.t.stopped);assert(server.t.sizes.size()==1);
 std::cout<<"Buffered JSON: full multi-block body, exact length, escaping, short-write close passed\n";
}
'''.replace('WRITER', writer)
cpp = build / 'json_response_test.cpp'
cpp.write_text(test)
binary = build / 'json_response_test'
subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined','-g',
               '-I'+str(next((root/'.pio/libdeps').glob('*/ArduinoJson/src'))),
               str(cpp),'-o',str(binary)],check=True)
subprocess.run([str(binary)],check=True)
