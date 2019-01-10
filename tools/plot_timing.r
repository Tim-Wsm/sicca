#!/usr/bin/env Rscript
library(ggplot2)
library(dplyr,  warn.conflicts = FALSE)
library(viridis, quietly = TRUE)

args <- commandArgs(trailingOnly = TRUE)


error_table <- read.csv(
    file = paste(args[1], "_error_table.csv", sep = ""),
    stringsAsFactors = F,
    strip.white = T,
    colClasses =
        c("size" = "numeric", "channels" = "character", "error" = "numeric",
          "threshold" = "numeric")
)

if (args %in% c("Flush_and_Reload", "Flush_and_Flush")){
    x_max <- 1024
    error_table <- error_table %>% filter(size < x_max)
} 

if (args %in% "Prime_and_Probe"){
    x_max <- 3000
    for(j in unique(error_table$channels)){
        for(i in max((error_table %>% filter(channels == j))$size):(x_max + 1)){
            error_table <- 
                rbind(error_table, 
                      data.frame(size = i, error = 0.5, channels = j, threshold = 0)) 
        }
    }
}



error_plot <- ggplot() +
        geom_line(data = error_table, size = 1,
                  aes(x = size, y = error, col = channels)) +
        labs(x = "Simultaneously Encoded Bits", y = "Error Probability [rate]", color = "#channels") +
        ylim(0, 0.5) +
        xlim(0, x_max) +
        scale_color_viridis(discrete = TRUE, option = "C", direction = -1) +
        theme_minimal() +
        theme(text = element_text(size = 20))


ggsave(paste(args[1], "_error_table.pdf", sep = ""),
       error_plot, height = 7, width = 14, device = cairo_pdf)
