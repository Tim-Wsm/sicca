#!/usr/bin/env Rscript
library(ggplot2)
library(purrr)
library(dplyr, warn.conflicts = FALSE)
library(foreach, warn.conflicts = FALSE)
library(iterators)
library(parallel)
library(doParallel)
library(rootSolve)
library(proto)
library(gsubfn)
library(RSQLite)
library(sqldf)
library(viridisLite)
library(viridis)


get_density_fn <- function(timings){
    if(length(unique(timings)) == 1){
        density_data <-density(timings, n=100000, from=min(timings), to=max(timings), bw=1)
    } else{
        density_data <- density(timings, n=100000, from=min(timings), to=max(timings))
    } 
    
    
    if(length(unique(density_data$x)) == 1){
        return(function(x) density_data[1])
    } else {
        return(approxfun(density_data, yleft=0, yright=0))
    }
}

calc_threshold <- function(one_timings, zero_timings){
    one_density_fn <- get_density_fn(one_timings)
    zero_density_fn <- get_density_fn(zero_timings)

    one_error <- function(vec) map_dbl(vec, function(x){
        if(x < min(one_timings)){
            return(0)
        } else if(max(one_timings) < x){
            return(1)
        } else {
            i <- integrate(one_density_fn, lower=min(one_timings), upper=x,
                           subdivisions=50000, rel.tol=0.001)
            if(0.001 < i$abs.error){
                warning(paste("abs.error for integrate was", i$abs.error))
            }
            return(i$value)
        }
    })
   
    
    zero_error <- function(vec) map_dbl(vec, function(x) {
        if(x < min(zero_timings)){
            return(1)
        } else if(max(zero_timings) < x){
            return(0)
        } else {
            i <- integrate(zero_density_fn, lower=x, upper=max(zero_timings),
                           subdivisions=50000, rel.tol=0.001)
            if(0.001 < i$abs.error){
                warning(paste("abs.error for integrate was ", i$abs.error))
            }
            return(i$value)
        }
    })

    derived_combined_error <- function(x) one_density_fn(x) - zero_density_fn(x)
   
    combined_error <- function(x) one_error (x) + zero_error (x)

    complete_data <- c(one_timings, zero_timings)
    
    #png("test.png")
    #rang <- seq(min(complete_data),max(complete_data), 0.01)
    #plot(rang, derived_combined_error(rang), type="l")
    #dev.off()

    #roots <- uniroot.all(derived_combined_error, lower=min(complete_data)-1, upper=max(complete_data)+1)
    #smallest_error <- 100
    #best_root <- NaN
    #for(root in roots){
    #    if(combined_error(root) < smallest_error){
    #        smallest_error <- combined_error(root)
    #        best_root <- root
    #    } 
    #}
    #print(smallest_error)
    #print(best_root)

    optimize(combined_error, lower=min(complete_data)-1, upper=max(complete_data)+1)
}

plot_combined_density <- function(timings){
   
    threshold <- calc_threshold(timings)
    
    print(threshold)
   
    annotation_text <- paste("best threshold at", round(threshold$minimum, digits=2))
    annotation_text <- paste(annotation_text, "with an error of")
    annotation_text <- paste(annotation_text, round(threshold$objective * 100, digits=2))
    annotation_text <- paste(annotation_text, "%", sep="")

    time = c(f_timings$one, f_timings$zero)
    ground_truth = c(rep("one", times=length(f_timings$one)),
                     rep("zero", times=length(f_timings$zero)))
    density_data <- data.frame(time, ground_truth)
 
    final_plot <- ggplot(density_data, aes(x = time, fill = ground_truth)) + 
        geom_density(alpha = 0.5, n = 1000) + 
        ggtitle(encoding_type) +
        geom_vline(aes(xintercept=threshold$minimum)) + 
        labs(subtitle = annotation_text) +
        theme_minimal()

    ggsave(paste(encoding_type, ".png", sep=""), plot = final_plot)
}

calc_error_table_old <- function(timings){
    sizes <- c()
    channels <- c()
    errors <- c()
    thresholds <- c()

    cl <- makeCluster(4)
    registerDoParallel(cl)

    foreach(channel=unique(timings$channels)) %do% {
        for(s in unique(timings$size)){
            f_timings <- filter(timings, channels==channel, size==s)
            one_timings <- 
                f_timings$one[f_timings$one < quantile(f_timings$one, 0.99)]
            zero_timings <- 
                f_timings$zero[f_timings$zero< quantile(f_timings$zero, 0.99)]
            if(0 < length(zero_timings) &&  0 < length(one_timings)){
               
                error_handling <- function(w) {
                    print(paste("Could not handle channel", channel, " size ", 
                                s, "\nMessage:", w$message, collapse=""))
                }

                result = tryCatch({
                    threshold <- calc_threshold(one_timings, zero_timings)

                    sizes <- c(sizes, s)
                    channels <- c(channels, channel)
                    errors <- c(errors, threshold$objective)
                    thresholds <- c(thresholds, threshold$minimum)
                }, warning = error_handling, error = error_handling)
            }
            gc(TRUE)
        }
    }

    error_table <- data.frame(size=sizes, channel=channels, error=errors, threshold=thresholds)
    error_table <- error_table %>% arrange(error)
    error_table
}

calc_error_table <- function(file_path){
    channels <- read.csv.sql(file_path, sql = "select distinct channels from file")$channels

    cl <- makeCluster(4)
    registerDoParallel(cl)

    exported_fn <- c('calc_threshold', 'get_density_fn', 'map_dbl', 'print', 'read.csv.sql', 'foreach', '%do%')

    error_table <- foreach(channel=channels, .combine='rbind',.export=exported_fn) %do% {
        sql_statement <- paste("select distinct size from file where channels =", channel)
        sizes <-read.csv.sql(file_path, sql=sql_statement)$size
        print(sql_statement)
       
        foreach(size=sizes, .combine='rbind', .export=exported_fn) %dopar% {
            sql_statement <- paste("select one, zero from file where channels =", channel, "and size =", size)
            timings <- as.matrix(read.csv.sql(file_path, sql=sql_statement))

            one_timings <-  timings[timings[,"one"]  < quantile(timings[,"one"],  0.99),][,"one"]
            zero_timings <- timings[timings[,"zero"] < quantile(timings[,"zero"], 0.99),][,"zero"]
            
            error_handling <- function(w) {
                print(paste("Could not handle channel", channel, " size ", 
                            size, "\nMessage:", w$message, collapse=""))
            }

            result = tryCatch({
                threshold <- calc_threshold(one_timings, zero_timings)
            }, warning = error_handling, error = error_handling)
            
            gc(verbose=FALSE)
            
            return(data.frame(
                        size=size, 
                        channel=channel, 
                        error=threshold$objective, 
                        threshold=threshold$minimum
            ))
        }
    }
    closeAllConnections()
    error_table
}


plot_error_table <- function(error_table, file_name){
    #formated_table <- foreach(channel_id=error_table$channels, .combine='rbind', .export=c("%>%", "select")) %do% {
        #error_table %>% select(size, error, channels) %>% filter(channels == channel_id) %>%  mutate(channels=toString(channel_id))
    #}
    #error_plot <- ggplot(formated_table, aes(x=size, y=error, col=channels)) + 

    error_plot <- ggplot() + 
        #geom_line(data=error_table %>% filter(channels=="1" | channels=="2"), size=1.5,aes(x=size, y=error, col=channels)) +
        #geom_line(data=error_table %>% filter(channels !="1" & channels!="2"), size=0.1,aes(x=size, y=error, col=channels)) +
        #geom_smooth(data=error_table %>% filter(channels !="1" & channels!="2"), method = "gam", formula = y ~ splines::ns(x, 2), size=1.5, se=FALSE,aes(x=size, y=error, col=channels)) +
        geom_line(data=error_table %>% filter(size < 1024), size=1, aes(x=size, y=error, col=channels)) +
        #geom_smooth(data=error_table %>% filter(size < 2048), method="loess", formula = y ~ x, size=1.5, se=FALSE,aes(x=size, y=error, col=channels)) +
        ylab("Error Probability") +
        xlab("Amount of Simultaneously Encoded Bits") +
        ylim(0,0.5) +
        scale_color_viridis(discrete=TRUE, option = "C", direction=-1) +
        theme_minimal() +
        theme(text = element_text(size=20))
        

    ggsave(file_name, error_plot, height=7, width=14)
}

plot_error_for_histogram <- function(histogram, file_name){

    filtered_histogram <- histogram %>% filter(100 < bucket & bucket != 0)

    p <- ggplot(histogram, aes(x=threshold, y=error, color=value)) +
        geom_line(size=1.5) + 
        ylab("Error Probability") +
        xlab("Threshold") +
        xlim(min(filtered_histogram$threshold) - 1, max(filtered_histogram$threshold) + 1) + 
        theme(text = element_text(size=20)) +
        scale_color_viridis(discrete=TRUE, option = "C") +
        scale_fill_viridis(discrete=TRUE,option = "C") +
        theme_minimal()
        #scale_color_manual(values=c("#00cc00", "#0000cc", "#cc0000"))

    ggsave(file_name, p, height=7, width=7)
}


plot_histogram <- function(histogram, file_name){
    filtered_histogram <- histogram %>% filter(100 < bucket & bucket != 0 & value != "combined")

    p <- ggplot(filtered_histogram, aes(threshold, bucket)) +
        geom_bar(aes(fill=value), stat="identity", position="dodge") + 
        ylab("Amount of Measurements") +
        xlab("Threshold") +
        theme_minimal() +
        xlim(100, 140) + 
        theme(text = element_text(size=20)) +
        scale_fill_viridis(discrete=TRUE,option = "C")
#        scale_fill_manual("value", values=c("one"="#0000cc", "zero"="#cc0000"))
    
    ggsave(file_name, p, height=7,width=7, device = cairo_pdf)
}

args = commandArgs(trailingOnly=TRUE)

#error_table <- calc_error_table(paste(args[1], "_timings.csv", sep=""))
#error_table <- calc_error_table(timings)
error_table <- read.csv(
    file=paste(args[1], "_error_table.csv", sep=""),
    stringsAsFactors=F,
    strip.white=T,
    colClasses= c("size"="numeric", "channels"="character", "error"="numeric", "threshold"="numeric")
)
#error_table <- error_table %>% arrange(error)
plot_error_table(error_table, paste(args[1], "_error_table.pdf", sep=""))
#write.csv(error_table, file=paste(args[1], "_error_table.csv", sep=""), row.names=FALSE)

# plot_combined_density(timings[timings)
