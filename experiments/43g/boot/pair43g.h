/* 43G: the original /ios and /state directories on disk are preserved.
 * The trial's state mount is a sibling. Resolve only a closed, hashed set. */
#define GROOT43 "/state/graphics43g"
#define KC43G GROOT43 "/kernel.kc"
#include "package43g.h"

static int shape43g(const struct stat *s,dev_t dev,int is_dir){
    return s->st_dev==dev && s->st_uid==0 && s->st_gid==0 &&
        (is_dir?(S_ISDIR(s->st_mode) && (s->st_mode&07777)==0700):
        (S_ISREG(s->st_mode) && (s->st_mode&07777)==0600 && s->st_nlink==1));
}
static int dir43g(const char *path,dev_t dev,const char *a,const char *b){
    int fd=open(path,O_RDONLY|O_CLOEXEC|O_DIRECTORY|O_NOFOLLOW);
    struct stat s;
    if(fd<0)return 0;
    if(fstat(fd,&s) || !shape43g(&s,dev,1)){close(fd);return 0;}
    DIR *d=fdopendir(fd);
    if(!d){close(fd);return 0;}
    unsigned mask=0;
    for(;;){
        errno=0;struct dirent *e=readdir(d);
        if(!e){if(errno)mask|=4;break;}
        if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
        if(!strcmp(e->d_name,a))mask|=1;
        else if(b&&!strcmp(e->d_name,b))mask|=2;
        else {mask|=4;break;}
    }
    return closedir(d)==0 && mask==(b?3u:1u);
}
static int digest43g(const struct item *it,dev_t dev){
    int fd=open(it->path,O_RDONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);
    if(fd<0)return 0;
    struct stat s;struct hash42d ctx;unsigned char digest[32];
    int ok=!fstat(fd,&s) && shape43g(&s,dev,0) && s.st_size==it->size;
    if(!ok){close(fd);return 0;}
    static unsigned char buf[262144];
    ok=!start42d(&ctx,1);
    off_t pos=0;
    while(ok&&pos<it->size){
        if(stopping()||(!lab && pos%(32<<20)==0&&!verify_power_q3())){ok=0;break;}
        ssize_t n=read(fd,buf,sizeof buf);
        if(n<0&&errno==EINTR)continue;
        if(n<=0||add42d(&ctx,buf,n)){ok=0;break;}
        pos+=n;
    }
    ok=ok && pos==it->size && !done42d(&ctx,digest) && !memcmp(digest,it->digest,32);
    clear42d(&ctx);close(fd);
    return ok;
}
static int pair43g(void){
    if(lab || !s42_readback(S42_STATE,0) || !s42_readback(S42_IOS,1))return 0;
    if(!dir43g(GROOT43,makedev(259,45),"kernel.kc","kernel") ||
       !dir43g(GROOT43 "/kernel",makedev(259,45),"20F66",NULL) ||
       !dir43g(GROOT43 "/kernel/20F66",makedev(259,45),"gpuaddon","gpuaddon.cdhashes"))return 0;
    for(unsigned i=0;i<3;i++)if(!digest43g(&gpu_items43g[i],makedev(259,45))){
        dprintf(logfd,"KEY2 43G rejected %s\n",gpu_items43g[i].path);
        return 0;
    }
    return 1;
}
static int lab43g(void){
    if(!lab||pair43g())return 1;
    const char *dir="/tmp/test43g",*p="/tmp/test43g/a";
    struct stat s;
    if(mkdir(dir,0700)||stat(dir,&s))return 2;
    int fd=open(p,O_CREAT|O_EXCL|O_WRONLY|O_NOFOLLOW|O_CLOEXEC,0600);
    if(fd<0||write(fd,"abc",3)!=3||close(fd))return 3;
    struct item it={p,3,{0}};
    if(mbedtls_sha256((const unsigned char*)"abc",3,it.digest,0))return 4;
    if(!dir43g(dir,s.st_dev,"a",NULL) || !digest43g(&it,s.st_dev) ||
       dir43g(dir,s.st_dev,"a","b") || digest43g(&it,s.st_dev^1))return 5;
    it.digest[1]^=1;
    if(digest43g(&it,s.st_dev))return 6;
    it.digest[1]^=1;
    const char *x="/tmp/test43g/extra";
    if(link(p,x)||dir43g(dir,s.st_dev,"a",NULL)||digest43g(&it,s.st_dev)||unlink(x))return 7;
    if(symlink(p,x))return 8;
    it.path=x;
    if(digest43g(&it,s.st_dev)||unlink(x)||unlink(p)||rmdir(dir))return 9;
    puts("PASS 43G package SHA, sibling whitelist, missing files, extra files, device, hardlink, symlink and lab exclusion");
    return 0;
}
