idf_component_register(SRCS "main.c"
                    "LED/LED.c"
                    "uart/uart1.c"
                    "uart/uart2.c"
                    "NOW_MASTER/now_master.c"
                    "NOW_MASTER/now_master.c"
                    INCLUDE_DIRS "." "LED" "uart"  "NOW_MASTER" )
