#!/usr/bin/env Rscript
library(ggplot2)
library(dplyr, warn.conflicts = FALSE)
library(viridis, quietly = TRUE)



plot_error_for_histogram <- function(histogram, file_name){

    filtered_histogram <- histogram %>%
        filter(100 < bucket & bucket != 0)
    
    histogram <- histogram %>%
        mutate(value = factor(value, levels=c("one", "combined", "zero")))
    
    error_plot <- 
        ggplot(histogram,
               aes(x = threshold, y = error, color = value, order =  )) +
        geom_line(size = 1.5) +
        labs(x = "Threshold [tick]",
             y = "Error Probability [rate]", color = "") +
        xlim(min(filtered_histogram$threshold) - 1,
             max(filtered_histogram$threshold) + 1) +
        theme_minimal() +
        scale_color_viridis(discrete = TRUE, option = "C") +
        scale_fill_viridis(discrete = TRUE, option = "C") +
        theme(text = element_text(size = 20), legend.position = "bottom")

    ggsave(file_name, error_plot, height = 7, width = 7, device = cairo_pdf)
}



plot_histogram <- function(histogram, file_name){
    filtered_histogram <- histogram %>%
        filter(100 < bucket & bucket != 0 & value != "combined")

    p <- ggplot(filtered_histogram, aes(threshold, bucket)) +
        geom_bar(aes(fill = value), stat = "identity", position = "dodge") +
        labs(x = "Threshold [tick]",
             y = "Amount of Measurements [rate]", color = "#channels") +
        theme_minimal() +
        xlim(100, 140) +
        scale_fill_viridis(discrete = TRUE, option = "C") +
        theme(text = element_text(size = 20))

    ggsave(file_name, p, height = 7, width = 7, device = cairo_pdf)
}

args <- commandArgs(trailingOnly = TRUE)

histogram_table <- read.csv(
    file = paste(args[1], "_histogram.csv", sep = ""),
    stringsAsFactors = F,
    strip.white = T,
    colClasses = c("size" = "numeric", "error" = "numeric",
                   "value" = "character", "bucket" = "numeric")
)

plot_error_for_histogram(histogram_table,
                         paste(args[1], "_histogram_errors.pdf", sep = ""))
plot_histogram(histogram_table, paste(args[1], "_histogram.pdf", sep = ""))
