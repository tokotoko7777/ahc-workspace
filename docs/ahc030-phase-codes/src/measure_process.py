import os,sys,time,resource,subprocess
start=time.monotonic()
print('affinity',','.join(map(str,sorted(os.sched_getaffinity(0)))),flush=True)
z=subprocess.run(sys.argv[1:])
t=resource.getrusage(resource.RUSAGE_CHILDREN)
print(f'resource elapsed_seconds={time.monotonic()-start:.3f}, cpu_seconds={t.ru_utime+t.ru_stime:.3f}, max_rss_kib={t.ru_maxrss}, status={z.returncode}',flush=True)
sys.exit(z.returncode)
