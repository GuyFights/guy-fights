// The game's balance tools (sim/Tools, unchanged), built into the extension with their main() renamed, so Godot can run them.
#pragma once
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <process.h>
#include <io.h>
#endif
int gf_tool_hash_sweep(int,char**);int gf_tool_challenge_sim(int,char**);int gf_tool_ai_sim(int,char**);int gf_tool_henchmen_sim(int,char**);
namespace gftools {
inline int run(std::vector<std::string> args,const std::filesystem::path& output){
#ifdef _WIN32
 struct Job {std::vector<std::string> args;std::filesystem::path output;int result{-1};} job{std::move(args),output};
 auto work=[](void* data)->unsigned{
  Job& j=*static_cast<Job*>(data);int(*tool)(int,char**)=nullptr;const auto& name=j.args[0];
  if(name=="hash_sweep")tool=gf_tool_hash_sweep;else if(name=="challenge_sim")tool=gf_tool_challenge_sim;else if(name=="ai_sim")tool=gf_tool_ai_sim;else if(name=="henchmen_sim")tool=gf_tool_henchmen_sim;
  if(!tool)return 0;std::vector<char*> argv;for(auto& a:j.args)argv.push_back(a.data());argv.push_back(nullptr);
  // The engine prints through the same standard output, so it is moved to the file for the run and then put back.
  std::fflush(stdout);const int saved=_dup(_fileno(stdout));
  FILE* file{};if(_wfreopen_s(&file,j.output.c_str(),L"w",stdout)==0){j.result=tool(int(j.args.size()),argv.data());std::fflush(stdout);if(saved<0||_dup2(saved,_fileno(stdout))!=0)_wfreopen_s(&file,L"NUL",L"w",stdout);}
  if(saved>=0){SetStdHandle(STD_OUTPUT_HANDLE,reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(stdout))));_close(saved);}return 0;};
 // The tools keep whole worlds on the stack; give them the room their own programs reserve, and more.
 const auto thread=reinterpret_cast<HANDLE>(_beginthreadex(nullptr,64u*1024*1024,work,&job,STACK_SIZE_PARAM_IS_A_RESERVATION,nullptr));if(!thread)return -1;
 WaitForSingleObject(thread,INFINITE);CloseHandle(thread);return job.result;
#else
 (void)args;(void)output;return -1;
#endif
}
}
