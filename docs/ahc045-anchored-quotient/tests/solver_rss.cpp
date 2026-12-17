// This local test wrapper forwards the exact interactive stdin/stdout unchanged.
#include <cerrno>
#include <cstdio>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
int main(int argc,char** argv){
    if(argc!=2)return 3;
    pid_t p=fork();if(p<0)return 4;
    if(p==0){execl(argv[1],argv[1],static_cast<char*>(nullptr));_exit(127);}
    rusage usage{};int status=-1;pid_t w;
    do{w=wait4(p,&status,0,&usage);}while(w<0&&errno==EINTR);
    if(w<0)return 5;
    double mean=usage.ru_utime.tv_sec+usage.ru_utime.tv_usec*0.000001
                +usage.ru_stime.tv_sec+usage.ru_stime.tv_usec*0.000001;
    std::fprintf(stderr,"D2_SOLVER_CPU %.6f\n",mean);
    std::fprintf(stderr,"AHC_SOLVER_RSS %ld KiB\n",usage.ru_maxrss);
    return WIFEXITED(status)?WEXITSTATUS(status):128+(WIFSIGNALED(status)?WTERMSIG(status):1);
}
