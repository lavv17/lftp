#include <config.h>
#include <stdio.h>
#include <string.h>
#include "Resolver.h"
#include "ResMgr.h"
#include "log.h"

char *program_name;

static int run_resolver(bool use_fork,const char *host,const char *port,
			const char *expect_addr,int expect_port,
			bool expect_loopback,const char *expect_err_prefix)
{
   ResMgr::Set("dns:use-fork",0,use_fork?"yes":"no");

   SMTaskRef<Resolver> r(new Resolver(host,port));
   r->NoCache();

   while(!r->Done())
   {
      SMTask::Schedule();
      if(!r->Done())
	 SMTask::Block();
   }

   if(expect_err_prefix)
   {
      if(!r->Error())
      {
	 fprintf(stderr,"FAIL (use_fork=%d, %s:%s): expected error, got %d addresses\n",
		 use_fork,host,port,r->GetResultNum());
	 return 1;
      }
      if(strncmp(r->ErrorMsg(),expect_err_prefix,strlen(expect_err_prefix))!=0)
      {
	 fprintf(stderr,"FAIL (use_fork=%d, %s:%s): unexpected error '%s' (expected prefix '%s')\n",
		 use_fork,host,port,r->ErrorMsg(),expect_err_prefix);
	 return 1;
      }
      return 0;
   }

   if(r->Error())
   {
      fprintf(stderr,"FAIL (use_fork=%d, %s:%s): %s\n",
	      use_fork,host,port,r->ErrorMsg());
      return 1;
   }
   if(r->GetResultNum()<1)
   {
      fprintf(stderr,"FAIL (use_fork=%d, %s:%s): expected >=1 address, got %d\n",
	      use_fork,host,port,r->GetResultNum());
      return 1;
   }

   const sockaddr_u &addr=r->Result()[0];
   if(expect_addr && strcmp(addr.address(),expect_addr)!=0)
   {
      fprintf(stderr,"FAIL (use_fork=%d, %s:%s): address '%s' != '%s'\n",
	      use_fork,host,port,addr.address(),expect_addr);
      return 1;
   }
   if(expect_loopback && !addr.is_loopback())
   {
      fprintf(stderr,"FAIL (use_fork=%d, %s:%s): address '%s' is not loopback\n",
	      use_fork,host,port,addr.address());
      return 1;
   }
   if(addr.port()!=expect_port)
   {
      fprintf(stderr,"FAIL (use_fork=%d, %s:%s): port %d != %d\n",
	      use_fork,host,port,addr.port(),expect_port);
      return 1;
   }
   return 0;
}

int main(int argc,char **argv)
{
   program_name=argv[0];
   ResMgr::ClassInit();
   Log::global=new Log("debug");

   ResMgr::Set("dns:fatal-timeout",0,"2");
   ResMgr::Set("dns:max-retries",0,"1");

   int failed=0;
   for(int i=0; i<2; i++)
   {
      bool use_fork=(i==1);
      failed|=run_resolver(use_fork,"127.0.0.1","80","127.0.0.1",80,true,0);
      failed|=run_resolver(use_fork,"localhost","80",0,80,true,0);
      failed|=run_resolver(use_fork,"127.0.0.1","nonexistent-lftp-service",
			   0,0,false,"nonexistent-lftp-service:");
   }
   return failed;
}
