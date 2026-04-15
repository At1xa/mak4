#import "dock-items.hpp"
#include <cstdio>
int main(int argc,char **argv){@autoreleasepool{
    if(argc<2 || argc>3 || (strcmp(argv[1],"list") && strcmp(argv[1],"watch") && strcmp(argv[1],"open")) || (!strcmp(argv[1],"open")?argc!=3:argc!=2)){
        fputs("usage: panel-items list | watch | open ITEM_ID\n",stderr);return 2;
    }
    MAK4DockItems *model=[MAK4DockItems new];
    auto output=^(NSArray *items,NSUInteger revision){
        NSData *data=[NSJSONSerialization dataWithJSONObject:@{@"revision":@(revision),@"items":items} options:NSJSONWritingSortedKeys error:nil];
        fwrite(data.bytes,1,data.length,stdout);fputc('\n',stdout);fflush(stdout);
    };
    if(!strcmp(argv[1],"watch")){model.changed=output;[model start];[NSRunLoop.mainRunLoop run];}
    else {
        [model refresh];
        if(!strcmp(argv[1],"list"))output(model.items,model.revision);
        else {
            __block BOOL done=NO;__block int result=0;
            [model openItem:[NSString stringWithUTF8String:argv[2]] completion:^(NSError *error){if(error){fprintf(stderr,"%s\n",error.localizedDescription.UTF8String);result=1;}done=YES;}];
            while(!done)[NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.1]];
            return result;
        }
    }
    [model stop];return 0;
}}
